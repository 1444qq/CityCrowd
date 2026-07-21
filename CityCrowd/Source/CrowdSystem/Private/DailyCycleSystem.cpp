#include "DailyCycleSystem.h"

ADailyCycleSystem::ADailyCycleSystem()
{
    PrimaryActorTick.bCanEverTick = false;
}

void ADailyCycleSystem::BeginPlay()
{
    Super::BeginPlay();

    if (CustomSchedules.Num() == 0)
    {
        InitializeDefaultSchedules();
    }
}

void ADailyCycleSystem::InitializeDefaultSchedules()
{
    AllSchedules.Empty();

    AllSchedules.Add(CreateOfficeWorkerSchedule());
    AllSchedules.Add(CreateStudentSchedule());
    AllSchedules.Add(CreateTouristSchedule());
    AllSchedules.Add(CreateResidentSchedule());

    UE_LOG(LogTemp, Log, TEXT("Default daily schedules initialized for %d professions"), AllSchedules.Num());
}

FDailyActivity ADailyCycleSystem::GetCurrentActivity(ENPCProfession Profession, float CurrentTime) const
{
    // 查找职业日程
    const FProfessionSchedule* Schedule = nullptr;
    for (const FProfessionSchedule& Sched : AllSchedules)
    {
        if (Sched.Profession == Profession)
        {
            Schedule = &Sched;
            break;
        }
    }

    if (!Schedule)
    {
        // 返回默认空闲活动
        FDailyActivity DefaultActivity;
        DefaultActivity.ActivityName = TEXT("Idle");
        DefaultActivity.ActivityState = ENPCActivityState::Idle;
        DefaultActivity.StartTime = 0.0f;
        DefaultActivity.EndTime = 24.0f;
        return DefaultActivity;
    }

    // 查找当前时间段的活动
    for (const FDailyActivity& Activity : Schedule->Activities)
    {
        if (CurrentTime >= Activity.StartTime && CurrentTime < Activity.EndTime)
        {
            return Activity;
        }
    }

    // 跨午夜处理
    for (const FDailyActivity& Activity : Schedule->Activities)
    {
        if (Activity.StartTime > Activity.EndTime) // 跨午夜
        {
            if (CurrentTime >= Activity.StartTime || CurrentTime < Activity.EndTime)
            {
                return Activity;
            }
        }
    }

    // 默认空闲
    FDailyActivity DefaultActivity;
    DefaultActivity.ActivityName = TEXT("Idle");
    DefaultActivity.ActivityState = ENPCActivityState::Idle;
    DefaultActivity.StartTime = 0.0f;
    DefaultActivity.EndTime = 24.0f;
    return DefaultActivity;
}

FProfessionSchedule ADailyCycleSystem::GetSchedule(ENPCProfession Profession) const
{
    for (const FProfessionSchedule& Sched : AllSchedules)
    {
        if (Sched.Profession == Profession)
        {
            return Sched;
        }
    }
    return FProfessionSchedule();
}

FProfessionSchedule ADailyCycleSystem::CreateOfficeWorkerSchedule()
{
    FProfessionSchedule Schedule;
    Schedule.Profession = ENPCProfession::OfficeWorker;

    // 06:00-08:00 起床、早餐
    FDailyActivity WakeUp;
    WakeUp.ActivityName = TEXT("Wake Up & Breakfast");
    WakeUp.StartTime = 6.0f;
    WakeUp.EndTime = 8.0f;
    WakeUp.ActivityState = ENPCActivityState::Idle;
    WakeUp.TargetDistrictType = ECityDistrictType::Residential;
    Schedule.Activities.Add(WakeUp);

    // 08:00-09:00 通勤
    FDailyActivity Commute;
    Commute.ActivityName = TEXT("Commute to Work");
    Commute.StartTime = 8.0f;
    Commute.EndTime = 9.0f;
    Commute.ActivityState = ENPCActivityState::Commuting;
    Commute.TargetDistrictType = ECityDistrictType::Commercial;
    Schedule.Activities.Add(Commute);

    // 09:00-12:00 工作
    FDailyActivity WorkMorning;
    WorkMorning.ActivityName = TEXT("Morning Work");
    WorkMorning.StartTime = 9.0f;
    WorkMorning.EndTime = 12.0f;
    WorkMorning.ActivityState = ENPCActivityState::Working;
    WorkMorning.TargetDistrictType = ECityDistrictType::Commercial;
    Schedule.Activities.Add(WorkMorning);

    // 12:00-13:00 午餐
    FDailyActivity Lunch;
    Lunch.ActivityName = TEXT("Lunch Break");
    Lunch.StartTime = 12.0f;
    Lunch.EndTime = 13.0f;
    Lunch.ActivityState = ENPCActivityState::Shopping;
    Lunch.TargetDistrictType = ECityDistrictType::Commercial;
    Schedule.Activities.Add(Lunch);

    // 13:00-17:00 下午工作
    FDailyActivity WorkAfternoon;
    WorkAfternoon.ActivityName = TEXT("Afternoon Work");
    WorkAfternoon.StartTime = 13.0f;
    WorkAfternoon.EndTime = 17.0f;
    WorkAfternoon.ActivityState = ENPCActivityState::Working;
    WorkAfternoon.TargetDistrictType = ECityDistrictType::Commercial;
    Schedule.Activities.Add(WorkAfternoon);

    // 17:00-18:00 下班通勤
    FDailyActivity CommuteHome;
    CommuteHome.ActivityName = TEXT("Commute Home");
    CommuteHome.StartTime = 17.0f;
    CommuteHome.EndTime = 18.0f;
    CommuteHome.ActivityState = ENPCActivityState::Commuting;
    CommuteHome.TargetDistrictType = ECityDistrictType::Residential;
    Schedule.Activities.Add(CommuteHome);

    // 18:00-22:00 休闲
    FDailyActivity Leisure;
    Leisure.ActivityName = TEXT("Leisure Time");
    Leisure.StartTime = 18.0f;
    Leisure.EndTime = 22.0f;
    Leisure.ActivityState = ENPCActivityState::Socializing;
    Leisure.TargetDistrictType = ECityDistrictType::Mixed;
    Leisure.bMandatory = false;
    Schedule.Activities.Add(Leisure);

    // 22:00-06:00 睡眠
    FDailyActivity Sleep;
    Sleep.ActivityName = TEXT("Sleep");
    Sleep.StartTime = 22.0f;
    Sleep.EndTime = 6.0f; // 跨午夜
    Sleep.ActivityState = ENPCActivityState::Resting;
    Sleep.TargetDistrictType = ECityDistrictType::Residential;
    Schedule.Activities.Add(Sleep);

    return Schedule;
}

FProfessionSchedule ADailyCycleSystem::CreateStudentSchedule()
{
    FProfessionSchedule Schedule;
    Schedule.Profession = ENPCProfession::Student;

    FDailyActivity WakeUp;
    WakeUp.ActivityName = TEXT("Wake Up");
    WakeUp.StartTime = 7.0f;
    WakeUp.EndTime = 8.0f;
    WakeUp.ActivityState = ENPCActivityState::Idle;
    Schedule.Activities.Add(WakeUp);

    FDailyActivity School;
    School.ActivityName = TEXT("School");
    School.StartTime = 8.0f;
    School.EndTime = 16.0f;
    School.ActivityState = ENPCActivityState::Working;
    Schedule.Activities.Add(School);

    FDailyActivity Leisure;
    Leisure.ActivityName = TEXT("After School");
    Leisure.StartTime = 16.0f;
    Leisure.EndTime = 22.0f;
    Leisure.ActivityState = ENPCActivityState::Socializing;
    Leisure.TargetDistrictType = ECityDistrictType::Park;
    Leisure.bMandatory = false;
    Schedule.Activities.Add(Leisure);

    FDailyActivity Sleep;
    Sleep.ActivityName = TEXT("Sleep");
    Sleep.StartTime = 22.0f;
    Sleep.EndTime = 7.0f;
    Sleep.ActivityState = ENPCActivityState::Resting;
    Schedule.Activities.Add(Sleep);

    return Schedule;
}

FProfessionSchedule ADailyCycleSystem::CreateTouristSchedule()
{
    FProfessionSchedule Schedule;
    Schedule.Profession = ENPCProfession::Tourist;

    FDailyActivity Explore;
    Explore.ActivityName = TEXT("Explore City");
    Explore.StartTime = 9.0f;
    Explore.EndTime = 12.0f;
    Explore.ActivityState = ENPCActivityState::Walking;
    Explore.TargetDistrictType = ECityDistrictType::Commercial;
    Schedule.Activities.Add(Explore);

    FDailyActivity Lunch;
    Lunch.ActivityName = TEXT("Lunch");
    Lunch.StartTime = 12.0f;
    Lunch.EndTime = 13.0f;
    Lunch.ActivityState = ENPCActivityState::Shopping;
    Schedule.Activities.Add(Lunch);

    FDailyActivity Sightseeing;
    Sightseeing.ActivityName = TEXT("Sightseeing");
    Sightseeing.StartTime = 13.0f;
    Sightseeing.EndTime = 18.0f;
    Sightseeing.ActivityState = ENPCActivityState::Walking;
    Sightseeing.TargetDistrictType = ECityDistrictType::Park;
    Schedule.Activities.Add(Sightseeing);

    FDailyActivity Evening;
    Evening.ActivityName = TEXT("Evening Entertainment");
    Evening.StartTime = 18.0f;
    Evening.EndTime = 23.0f;
    Evening.ActivityState = ENPCActivityState::Socializing;
    Evening.TargetDistrictType = ECityDistrictType::Mixed;
    Schedule.Activities.Add(Evening);

    FDailyActivity Sleep;
    Sleep.ActivityName = TEXT("Sleep");
    Sleep.StartTime = 23.0f;
    Sleep.EndTime = 9.0f;
    Sleep.ActivityState = ENPCActivityState::Resting;
    Schedule.Activities.Add(Sleep);

    return Schedule;
}

FProfessionSchedule ADailyCycleSystem::CreateResidentSchedule()
{
    FProfessionSchedule Schedule;
    Schedule.Profession = ENPCProfession::Resident;

    FDailyActivity Morning;
    Morning.ActivityName = TEXT("Morning Routine");
    Morning.StartTime = 7.0f;
    Morning.EndTime = 10.0f;
    Morning.ActivityState = ENPCActivityState::Idle;
    Schedule.Activities.Add(Morning);

    FDailyActivity Errands;
    Errands.ActivityName = TEXT("Run Errands");
    Errands.StartTime = 10.0f;
    Errands.EndTime = 12.0f;
    Errands.ActivityState = ENPCActivityState::Shopping;
    Errands.TargetDistrictType = ECityDistrictType::Mixed;
    Schedule.Activities.Add(Errands);

    FDailyActivity Lunch;
    Lunch.ActivityName = TEXT("Lunch");
    Lunch.StartTime = 12.0f;
    Lunch.EndTime = 13.0f;
    Lunch.ActivityState = ENPCActivityState::Idle;
    Schedule.Activities.Add(Lunch);

    FDailyActivity Leisure;
    Leisure.ActivityName = TEXT("Leisure");
    Leisure.StartTime = 13.0f;
    Leisure.EndTime = 18.0f;
    Leisure.ActivityState = ENPCActivityState::Socializing;
    Leisure.TargetDistrictType = ECityDistrictType::Park;
    Schedule.Activities.Add(Leisure);

    FDailyActivity Evening;
    Evening.ActivityName = TEXT("Evening at Home");
    Evening.StartTime = 18.0f;
    Evening.EndTime = 23.0f;
    Evening.ActivityState = ENPCActivityState::Idle;
    Schedule.Activities.Add(Evening);

    FDailyActivity Sleep;
    Sleep.ActivityName = TEXT("Sleep");
    Sleep.StartTime = 23.0f;
    Sleep.EndTime = 7.0f;
    Sleep.ActivityState = ENPCActivityState::Resting;
    Schedule.Activities.Add(Sleep);

    return Schedule;
}
