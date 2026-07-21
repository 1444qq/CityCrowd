/**
 * CityCrowd Standalone Validator
 * 
 * 独立于UE引擎的城市生成算法验证程序
 * 可直接在Linux上编译运行: g++ -std=c++17 -o city_validator standalone_validator.cpp && ./city_validator
 */

#include <iostream>
#include <vector>
#include <cmath>
#include <random>
#include <string>
#include <iomanip>
#include <algorithm>
#include <sstream>

// ============================================================
// 数据结构（对应UE代码中的结构）
// ============================================================

enum class ERoadType { Highway, Arterial, Local, Alley };
enum class ECityDistrictType { Commercial, Residential, Industrial, Park, Mixed, Government };

struct FVector2D {
    double X, Y;
    FVector2D() : X(0), Y(0) {}
    FVector2D(double x, double y) : X(x), Y(y) {}
    
    double Distance(const FVector2D& Other) const {
        double dx = X - Other.X;
        double dy = Y - Other.Y;
        return std::sqrt(dx * dx + dy * dy);
    }
    
    bool Equals(const FVector2D& Other, double Tolerance = 1.0) const {
        return std::abs(X - Other.X) < Tolerance && std::abs(Y - Other.Y) < Tolerance;
    }
    
    FVector2D GetSafeNormal() const {
        double len = std::sqrt(X * X + Y * Y);
        if (len < 1e-10) return FVector2D(0, 0);
        return FVector2D(X / len, Y / len);
    }
};

struct FRoadSegment {
    FVector2D StartPoint, EndPoint;
    ERoadType RoadType;
    double Width;
    
    FRoadSegment() : RoadType(ERoadType::Local), Width(12.0) {}
    FRoadSegment(const FVector2D& S, const FVector2D& E, ERoadType T, double W)
        : StartPoint(S), EndPoint(E), RoadType(T), Width(W) {}
};

struct FRoadIntersection {
    FVector2D Location;
    std::vector<int> ConnectedRoadIndices;
};

struct FCityBlock {
    FVector2D MinBounds, MaxBounds;
    ECityDistrictType DistrictType;
    FVector2D Center;
    double Area;
    double BuildingDensity;
    int BlockID;
    
    FCityBlock() : DistrictType(ECityDistrictType::Residential), Area(0), BuildingDensity(0.5), BlockID(-1) {}
};

struct FBuildingVariant {
    std::string Name;
    double BaseWidth, BaseDepth;
    int FloorCount;
    ECityDistrictType BuildingType;
    bool bHasRoofFeature, bHasPodium;
    int FacadeColorIndex;
    
    FBuildingVariant() : BaseWidth(20), BaseDepth(20), FloorCount(5),
        BuildingType(ECityDistrictType::Residential), bHasRoofFeature(false),
        bHasPodium(false), FacadeColorIndex(0) {}
};

struct FBuildingInstance {
    FVector2D Location;
    double RotationYaw;
    double ScaleX, ScaleY, ScaleZ;
    int VariantIndex;
    int BlockID;
    
    FBuildingInstance() : RotationYaw(0), ScaleX(1), ScaleY(1), ScaleZ(1), VariantIndex(0), BlockID(-1) {}
};

// ============================================================
// 生成参数
// ============================================================

struct FCityGenerationParameters {
    double CityWidth = 4000.0;
    double CityLength = 4000.0;
    double HighwaySpacing = 800.0;
    double ArterialSpacing = 400.0;
    double LocalStreetSpacing = 100.0;
    double HighwayWidth = 30.0;
    double ArterialWidth = 20.0;
    double LocalStreetWidth = 12.0;
    double SidewalkWidth = 3.0;
    double CommercialDensity = 0.8;
    double ResidentialDensity = 0.6;
    double IndustrialDensity = 0.5;
    int CommercialMinFloors = 5;
    int CommercialMaxFloors = 50;
    int ResidentialMinFloors = 3;
    int ResidentialMaxFloors = 30;
    double FloorHeight = 3.5;
    int MaxBuildingVariants = 20;
    int RandomSeed = 42;
    bool bGenerateTerrain = false;
    double TerrainMaxHeight = 20.0;
};

// ============================================================
// 城市生成器
// ============================================================

class CityGenerator {
public:
    FCityGenerationParameters Params;
    std::mt19937 RNG;
    
    std::vector<FRoadSegment> RoadSegments;
    std::vector<FRoadIntersection> Intersections;
    std::vector<FCityBlock> CityBlocks;
    std::vector<FBuildingVariant> Variants;
    std::vector<FBuildingInstance> BuildingInstances;
    
    double RoadCoverage = 0;
    double TotalRoadLength = 0;
    int HighwayCount = 0, ArterialCount = 0, LocalStreetCount = 0;
    
    CityGenerator(const FCityGenerationParameters& P) : Params(P) {
        RNG.seed(Params.RandomSeed);
    }
    
    void GenerateAll() {
        std::cout << "\n=== Starting City Generation ===\n\n";
        
        GenerateRoads();
        PartitionDistricts();
        GenerateVariants();
        PlaceBuildings();
        CalculateStats();
        
        PrintReport();
    }
    
    void GenerateRoads() {
        std::cout << "[1/4] Generating road network...\n";
        
        double HalfW = Params.CityWidth * 0.5;
        double HalfL = Params.CityLength * 0.5;
        
        // 水平主干道
        for (double Y = -HalfL + Params.HighwaySpacing * 0.5; Y < HalfL; Y += Params.HighwaySpacing) {
            AddRoad(FRoadSegment(FVector2D(-HalfW, Y), FVector2D(HalfW, Y), ERoadType::Highway, Params.HighwayWidth));
            HighwayCount++;
        }
        
        // 垂直主干道
        for (double X = -HalfW + Params.HighwaySpacing * 0.5; X < HalfW; X += Params.HighwaySpacing) {
            AddRoad(FRoadSegment(FVector2D(X, -HalfL), FVector2D(X, HalfL), ERoadType::Highway, Params.HighwayWidth));
            HighwayCount++;
        }
        
        // 次干道
        for (double BlockY = -HalfL; BlockY < HalfL; BlockY += Params.HighwaySpacing) {
            for (double BlockX = -HalfW; BlockX < HalfW; BlockX += Params.HighwaySpacing) {
                double BlockEndX = std::min(BlockX + Params.HighwaySpacing, HalfW);
                double BlockEndY = std::min(BlockY + Params.HighwaySpacing, HalfL);
                
                for (double Y = BlockY + Params.ArterialSpacing; Y < BlockEndY; Y += Params.ArterialSpacing) {
                    AddRoad(FRoadSegment(FVector2D(BlockX, Y), FVector2D(BlockEndX, Y), ERoadType::Arterial, Params.ArterialWidth));
                    ArterialCount++;
                }
                for (double X = BlockX + Params.ArterialSpacing; X < BlockEndX; X += Params.ArterialSpacing) {
                    AddRoad(FRoadSegment(FVector2D(X, BlockY), FVector2D(X, BlockEndY), ERoadType::Arterial, Params.ArterialWidth));
                    ArterialCount++;
                }
            }
        }
        
        // 支路（简化：在每个交叉点之间添加支路）
        for (size_t i = 0; i < Intersections.size(); i++) {
            for (size_t j = i + 1; j < Intersections.size(); j++) {
                double dx = std::abs(Intersections[i].Location.X - Intersections[j].Location.X);
                double dy = std::abs(Intersections[i].Location.Y - Intersections[j].Location.Y);
                
                if (dx <= Params.ArterialSpacing && dy <= Params.ArterialSpacing && dx > 10 && dy > 10) {
                    // 添加一条支路连接
                    if (std::uniform_real_distribution<>(0, 1)(RNG) < 0.3) {
                        AddRoad(FRoadSegment(Intersections[i].Location, Intersections[j].Location, ERoadType::Local, Params.LocalStreetWidth));
                        LocalStreetCount++;
                    }
                }
            }
        }
    }
    
    void AddRoad(const FRoadSegment& Road) {
        int idx = RoadSegments.size();
        RoadSegments.push_back(Road);
        
        // 更新交叉点
        int startIdx = FindOrCreateIntersection(Road.StartPoint);
        int endIdx = FindOrCreateIntersection(Road.EndPoint);
        
        Intersections[startIdx].ConnectedRoadIndices.push_back(idx);
        Intersections[endIdx].ConnectedRoadIndices.push_back(idx);
        
        TotalRoadLength += Road.StartPoint.Distance(Road.EndPoint);
    }
    
    int FindOrCreateIntersection(const FVector2D& Loc) {
        for (size_t i = 0; i < Intersections.size(); i++) {
            if (Intersections[i].Location.Equals(Loc, 1.0)) return i;
        }
        FRoadIntersection inter;
        inter.Location = Loc;
        Intersections.push_back(inter);
        return Intersections.size() - 1;
    }
    
    void PartitionDistricts() {
        std::cout << "[2/4] Partitioning districts...\n";
        
        double HalfW = Params.CityWidth * 0.5;
        double HalfL = Params.CityLength * 0.5;
        double BlockSize = 200.0;
        
        int BlockID = 0;
        for (double Y = -HalfL; Y < HalfL; Y += BlockSize) {
            for (double X = -HalfW; X < HalfW; X += BlockSize) {
                FCityBlock Block;
                Block.BlockID = BlockID++;
                Block.MinBounds = FVector2D(X, Y);
                Block.MaxBounds = FVector2D(std::min(X + BlockSize, HalfW), std::min(Y + BlockSize, HalfL));
                
                FVector2D Center = FVector2D((Block.MinBounds.X + Block.MaxBounds.X) * 0.5,
                                             (Block.MinBounds.Y + Block.MaxBounds.Y) * 0.5);
                
                // 跳过道路区域
                bool bNearHighway = false;
                for (const auto& Road : RoadSegments) {
                    if (Road.RoadType == ERoadType::Highway) {
                        double rminX = std::min(Road.StartPoint.X, Road.EndPoint.X) - Road.Width;
                        double rmaxX = std::max(Road.StartPoint.X, Road.EndPoint.X) + Road.Width;
                        double rminY = std::min(Road.StartPoint.Y, Road.EndPoint.Y) - Road.Width;
                        double rmaxY = std::max(Road.StartPoint.Y, Road.EndPoint.Y) + Road.Width;
                        if (Center.X >= rminX && Center.X <= rmaxX && Center.Y >= rminY && Center.Y <= rmaxY) {
                            bNearHighway = true;
                            break;
                        }
                    }
                }
                
                if (!bNearHighway) {
                    // 分配类型
                    double DistFromCenter = std::abs(Center.X) / (HalfW * 0.5);
                    double Rand = std::uniform_real_distribution<>(0, 1)(RNG);
                    
                    if (DistFromCenter < 0.15 && Rand < 0.85) {
                        Block.DistrictType = ECityDistrictType::Commercial;
                        Block.BuildingDensity = Params.CommercialDensity;
                    } else if (DistFromCenter < 0.3) {
                        Block.DistrictType = Rand < 0.4 ? ECityDistrictType::Mixed : ECityDistrictType::Commercial;
                        Block.BuildingDensity = (Params.CommercialDensity + Params.ResidentialDensity) * 0.5;
                    } else if (DistFromCenter < 0.6) {
                        if (Rand < 0.1) { Block.DistrictType = ECityDistrictType::Park; Block.BuildingDensity = 0.05; }
                        else if (Rand < 0.3) { Block.DistrictType = ECityDistrictType::Mixed; Block.BuildingDensity = 0.55; }
                        else { Block.DistrictType = ECityDistrictType::Residential; Block.BuildingDensity = Params.ResidentialDensity; }
                    } else {
                        if (Rand < 0.15) { Block.DistrictType = ECityDistrictType::Park; Block.BuildingDensity = 0.02; }
                        else if (Rand < 0.5) { Block.DistrictType = ECityDistrictType::Residential; Block.BuildingDensity = Params.ResidentialDensity * 0.7; }
                        else { Block.DistrictType = ECityDistrictType::Industrial; Block.BuildingDensity = Params.IndustrialDensity; }
                    }
                    
                    Block.Center = Center;
                    Block.Area = (Block.MaxBounds.X - Block.MinBounds.X) * (Block.MaxBounds.Y - Block.MinBounds.Y);
                    CityBlocks.push_back(Block);
                }
            }
        }
    }
    
    void GenerateVariants() {
        std::cout << "[3/4] Generating building variants...\n";
        
        // 商业建筑
        for (int i = 0; i < 6; i++) {
            FBuildingVariant v;
            v.Name = "Office_" + std::to_string(i + 1);
            v.BaseWidth = 20 + std::uniform_real_distribution<>(0, 20)(RNG);
            v.BaseDepth = 20 + std::uniform_real_distribution<>(0, 20)(RNG);
            v.FloorCount = std::uniform_int_distribution<>(Params.CommercialMinFloors, Params.CommercialMaxFloors)(RNG);
            v.BuildingType = ECityDistrictType::Commercial;
            v.bHasRoofFeature = std::uniform_real_distribution<>(0, 1)(RNG) < 0.6;
            v.bHasPodium = std::uniform_real_distribution<>(0, 1)(RNG) < 0.3;
            Variants.push_back(v);
        }
        
        // 购物中心
        for (int i = 0; i < 3; i++) {
            FBuildingVariant v;
            v.Name = "Mall_" + std::to_string(i + 1);
            v.BaseWidth = 50 + std::uniform_real_distribution<>(0, 30)(RNG);
            v.BaseDepth = 40 + std::uniform_real_distribution<>(0, 20)(RNG);
            v.FloorCount = std::uniform_int_distribution<>(3, 8)(RNG);
            v.BuildingType = ECityDistrictType::Commercial;
            v.bHasRoofFeature = true;
            v.bHasPodium = true;
            Variants.push_back(v);
        }
        
        // 住宅
        for (int i = 0; i < 5; i++) {
            FBuildingVariant v;
            v.Name = "Apartment_High_" + std::to_string(i + 1);
            v.BaseWidth = 15 + std::uniform_real_distribution<>(0, 15)(RNG);
            v.BaseDepth = 15 + std::uniform_real_distribution<>(0, 10)(RNG);
            v.FloorCount = std::uniform_int_distribution<>(15, Params.ResidentialMaxFloors)(RNG);
            v.BuildingType = ECityDistrictType::Residential;
            v.bHasRoofFeature = std::uniform_real_distribution<>(0, 1)(RNG) < 0.3;
            Variants.push_back(v);
        }
        
        for (int i = 0; i < 4; i++) {
            FBuildingVariant v;
            v.Name = "Apartment_Mid_" + std::to_string(i + 1);
            v.BaseWidth = 20 + std::uniform_real_distribution<>(0, 15)(RNG);
            v.BaseDepth = 12 + std::uniform_real_distribution<>(0, 8)(RNG);
            v.FloorCount = std::uniform_int_distribution<>(Params.ResidentialMinFloors, 12)(RNG);
            v.BuildingType = ECityDistrictType::Residential;
            v.bHasRoofFeature = std::uniform_real_distribution<>(0, 1)(RNG) < 0.5;
            Variants.push_back(v);
        }
        
        for (int i = 0; i < 3; i++) {
            FBuildingVariant v;
            v.Name = "Apartment_Low_" + std::to_string(i + 1);
            v.BaseWidth = 15 + std::uniform_real_distribution<>(0, 10)(RNG);
            v.BaseDepth = 10 + std::uniform_real_distribution<>(0, 5)(RNG);
            v.FloorCount = std::uniform_int_distribution<>(3, 6)(RNG);
            v.BuildingType = ECityDistrictType::Residential;
            v.bHasRoofFeature = std::uniform_real_distribution<>(0, 1)(RNG) < 0.7;
            Variants.push_back(v);
        }
        
        // 工业
        for (int i = 0; i < 5; i++) {
            FBuildingVariant v;
            v.Name = "Industrial_" + std::to_string(i + 1);
            v.BaseWidth = 30 + std::uniform_real_distribution<>(0, 40)(RNG);
            v.BaseDepth = 20 + std::uniform_real_distribution<>(0, 40)(RNG);
            v.FloorCount = std::uniform_int_distribution<>(1, 5)(RNG);
            v.BuildingType = ECityDistrictType::Industrial;
            v.bHasRoofFeature = false;
            v.bHasPodium = false;
            Variants.push_back(v);
        }
    }
    
    void PlaceBuildings() {
        std::cout << "[4/4] Placing buildings...\n";
        
        for (const auto& Block : CityBlocks) {
            double BW = Block.MaxBounds.X - Block.MinBounds.X;
            double BD = Block.MaxBounds.Y - Block.MinBounds.Y;
            if (BW < 20 || BD < 20) continue;
            
            double Spacing = 30.0;
            double Margin = 15.0;
            
            for (double Y = Block.MinBounds.Y + Margin; Y < Block.MaxBounds.Y - Margin; Y += Spacing) {
                for (double X = Block.MinBounds.X + Margin; X < Block.MaxBounds.X - Margin; X += Spacing) {
                    if (std::uniform_real_distribution<>(0, 1)(RNG) > Block.BuildingDensity) continue;
                    
                    // 选择变体
                    std::vector<int> matching;
                    for (size_t vi = 0; vi < Variants.size(); vi++) {
                        if (Variants[vi].BuildingType == Block.DistrictType ||
                            (Block.DistrictType == ECityDistrictType::Mixed &&
                             (Variants[vi].BuildingType == ECityDistrictType::Commercial ||
                              Variants[vi].BuildingType == ECityDistrictType::Residential))) {
                            matching.push_back(vi);
                        }
                    }
                    
                    if (matching.empty()) continue;
                    
                    int vi = matching[std::uniform_int_distribution<>(0, (int)matching.size() - 1)(RNG)];
                    const auto& Variant = Variants[vi];
                    
                    // 检查边界
                    double HalfW = Variant.BaseWidth * 0.5;
                    double HalfD = Variant.BaseDepth * 0.5;
                    if (X - HalfW < Block.MinBounds.X || X + HalfW > Block.MaxBounds.X ||
                        Y - HalfD < Block.MinBounds.Y || Y + HalfD > Block.MaxBounds.Y) continue;
                    
                    FBuildingInstance inst;
                    inst.Location = FVector2D(X + std::uniform_real_distribution<>(-2, 2)(RNG),
                                              Y + std::uniform_real_distribution<>(-2, 2)(RNG));
                    inst.VariantIndex = vi;
                    inst.BlockID = Block.BlockID;
                    inst.ScaleX = std::uniform_real_distribution<>(0.9, 1.1)(RNG);
                    inst.ScaleY = std::uniform_real_distribution<>(0.9, 1.1)(RNG);
                    inst.ScaleZ = std::uniform_real_distribution<>(0.95, 1.05)(RNG);
                    
                    BuildingInstances.push_back(inst);
                }
            }
        }
    }
    
    void CalculateStats() {
        double CityArea = Params.CityWidth * Params.CityLength;
        double TotalRoadArea = 0;
        for (const auto& Road : RoadSegments) {
            TotalRoadArea += Road.StartPoint.Distance(Road.EndPoint) * Road.Width;
        }
        RoadCoverage = (TotalRoadArea * 0.85) / CityArea;
    }
    
    void PrintReport() {
        int Com = 0, Res = 0, Ind = 0, Park = 0, Mix = 0;
        for (const auto& Block : CityBlocks) {
            switch (Block.DistrictType) {
                case ECityDistrictType::Commercial: Com++; break;
                case ECityDistrictType::Residential: Res++; break;
                case ECityDistrictType::Industrial: Ind++; break;
                case ECityDistrictType::Park: Park++; break;
                case ECityDistrictType::Mixed: Mix++; break;
                default: break;
            }
        }
        
        int TotalFloors = 0;
        int MaxFloors = 0;
        for (const auto& Inst : BuildingInstances) {
            if (Inst.VariantIndex >= 0 && Inst.VariantIndex < (int)Variants.size()) {
                int f = Variants[Inst.VariantIndex].FloorCount;
                TotalFloors += f;
                MaxFloors = std::max(MaxFloors, f);
            }
        }
        double AvgFloors = BuildingInstances.empty() ? 0 : (double)TotalFloors / BuildingInstances.size();
        
        std::cout << "\n";
        std::cout << "============================================\n";
        std::cout << "  CITY GENERATION REPORT\n";
        std::cout << "============================================\n";
        std::cout << "City Size:        " << Params.CityWidth << " x " << Params.CityLength << " m\n";
        std::cout << "--------------------------------------------\n";
        std::cout << "ROAD NETWORK:\n";
        std::cout << "  Highways:       " << HighwayCount << "\n";
        std::cout << "  Arterials:      " << ArterialCount << "\n";
        std::cout << "  Local Streets:  " << LocalStreetCount << "\n";
        std::cout << "  Total Roads:    " << RoadSegments.size() << "\n";
        std::cout << "  Intersections:  " << Intersections.size() << "\n";
        std::cout << "  Total Length:   " << std::fixed << std::setprecision(0) << TotalRoadLength << " m\n";
        std::cout << "  Road Coverage:  " << std::fixed << std::setprecision(1) << RoadCoverage * 100 << "%\n";
        std::cout << "--------------------------------------------\n";
        std::cout << "CITY BLOCKS:\n";
        std::cout << "  Total:          " << CityBlocks.size() << "\n";
        std::cout << "  Commercial:     " << Com << "\n";
        std::cout << "  Residential:    " << Res << "\n";
        std::cout << "  Industrial:     " << Ind << "\n";
        std::cout << "  Park:           " << Park << "\n";
        std::cout << "  Mixed:          " << Mix << "\n";
        std::cout << "--------------------------------------------\n";
        std::cout << "BUILDINGS:\n";
        std::cout << "  Variants:       " << Variants.size() << "\n";
        std::cout << "  Total:          " << BuildingInstances.size() << "\n";
        std::cout << "  Avg Floors:     " << std::fixed << std::setprecision(1) << AvgFloors << "\n";
        std::cout << "  Max Floors:     " << MaxFloors << "\n";
        std::cout << "  Max Height:     " << MaxFloors * Params.FloorHeight << " m\n";
        std::cout << "============================================\n";
        
        // 验证通过条件
        bool bPassed = true;
        std::cout << "\nVALIDATION:\n";
        
        auto check = [&](bool cond, const std::string& msg) {
            std::cout << "  " << (cond ? "[PASS]" : "[FAIL]") << " " << msg << "\n";
            if (!cond) bPassed = false;
        };
        
        check(RoadSegments.size() > 0, "Road segments generated");
        check(Intersections.size() > 0, "Intersections generated");
        check(RoadCoverage > 0 && RoadCoverage < 0.5, "Road coverage in valid range");
        check(CityBlocks.size() > 0, "City blocks partitioned");
        check(Com > 0, "Commercial districts exist");
        check(Res > 0, "Residential districts exist");
        check(Variants.size() > 0, "Building variants generated");
        check(BuildingInstances.size() > 0, "Buildings placed");
        check(AvgFloors > 0, "Average floors valid");
        check(MaxFloors >= AvgFloors, "Max floors >= average");
        check(BuildingInstances.size() > 100, "Sufficient building count (>100)");
        
        std::cout << "\n";
        std::cout << (bPassed ? "ALL VALIDATIONS PASSED" : "SOME VALIDATIONS FAILED") << "\n";
        std::cout << "============================================\n";
    }
};

// ============================================================
// Main
// ============================================================

int main() {
    std::cout << "CityCrowd Standalone Validator\n";
    std::cout << "===============================\n";
    
    FCityGenerationParameters Params;
    
    // 测试小城市
    std::cout << "\n--- Test 1: Small City (2km x 2km) ---\n";
    {
        FCityGenerationParameters SmallParams;
        SmallParams.CityWidth = 2000;
        SmallParams.CityLength = 2000;
        SmallParams.HighwaySpacing = 500;
        SmallParams.ArterialSpacing = 250;
        SmallParams.LocalStreetSpacing = 100;
        SmallParams.RandomSeed = 42;
        
        CityGenerator gen(SmallParams);
        gen.GenerateAll();
    }
    
    // 测试大城市
    std::cout << "\n--- Test 2: Large City (4km x 4km) ---\n";
    {
        FCityGenerationParameters LargeParams;
        LargeParams.CityWidth = 4000;
        LargeParams.CityLength = 4000;
        LargeParams.HighwaySpacing = 800;
        LargeParams.ArterialSpacing = 400;
        LargeParams.LocalStreetSpacing = 100;
        LargeParams.RandomSeed = 42;
        
        CityGenerator gen(LargeParams);
        gen.GenerateAll();
    }
    
    // 测试不同种子
    std::cout << "\n--- Test 3: Different Seeds ---\n";
    for (int seed : {42, 123, 999}) {
        std::cout << "\nSeed " << seed << ":\n";
        FCityGenerationParameters SeedParams;
        SeedParams.CityWidth = 2000;
        SeedParams.CityLength = 2000;
        SeedParams.RandomSeed = seed;
        
        CityGenerator gen(SeedParams);
        gen.GenerateRoads();
        gen.PartitionDistricts();
        gen.GenerateVariants();
        gen.PlaceBuildings();
        gen.CalculateStats();
        
        std::cout << "  Roads: " << gen.RoadSegments.size() 
                  << ", Blocks: " << gen.CityBlocks.size()
                  << ", Buildings: " << gen.BuildingInstances.size() << "\n";
    }
    
    return 0;
}
