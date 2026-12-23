#include "Session.h"
#include "WorkshopThemes.h"

namespace OD {
FBlueprintTrack FSession::NewCourse()const {
    using namespace Creation;
    FRandomStream Road(Seed),Shifts(Seed^0x73d),Props(Seed^0x4f4d);
    const auto& Car=Fleet[Id(GenVehicle)];
    FBlueprintTrack Plan;
    Plan.Vehicle=Car.Id;Plan.Start=Anchors[GenTheme];Plan.Heading=0;
    Plan.Title=FString::Printf(TEXT("%s %s %05d"),Places[GenTheme],GenCircuit?TEXT("Ring"):TEXT("Run"),Seed);
    const float Pace=FMath::Clamp(Car.TopSpeed*(.5f+.062f*GenLevel),19.f,84.f);
    const float Pull=FMath::Clamp(3.25f+Car.Power/Car.Mass*18.f,2.8f,12.f);
    const float Entry=FMath::Clamp(Pace*Pace/(2*Pull),132.f,308.f);
    // Give low-grip layouts wider entries and allow room to brake before
    // turn-in. Keep the stunt modules' takeoff and catch surfaces intact.
    constexpr float Traction[]={1.f,.99f,.76f,.64f,.7f,.75f,.44f};
    static_assert(UE_ARRAY_COUNT(Traction)==UE_ARRAY_COUNT(Roadsets));
    const float Grip=9.81f*Car.Grip*Traction[GenSurface];
    const float MinRadius=FMath::Max(Car.Length*10,67.f);
    const float Radius=FMath::Clamp(Pace*Pace/(Grip*(1.13f+.19f*GenTurns+.12f*GenLevel)),MinRadius,330.f);
    const bool Slow=Car.TopSpeed<37.f;
    const float Width=FMath::Max3(float(GenWidth),Car.Width*3.75f,GenShifts&&!GenClassOnly?13.f:9.f)+(1.f-Traction[GenSurface])*7.f;
    const float Goal=600.f*GenSize;
    // Generate half of a circuit and repeat its geometry at 180 degrees. The second
    // translation cancels the first even for laterally offset loops and chicanes.
    const float EndRadius=FMath::Clamp(Radius*(1.18f-.085f*GenTurns),MinRadius,FMath::Max(MinRadius,(Goal*.5f-242.f)/UE_PI));
    const float Target=GenCircuit?Goal*.5f-EndRadius*UE_PI:Goal;
    float Distance=0,Direction=0;
    auto Add=[&](const TCHAR* Type,float Length,float Bend=0,float Bank=0)->FPiece&{
        Distance+=Length;
        return Plan.Parts.Add_GetRef(FPiece{Type,Length,Bend,Width,Bank,{}});
    };
    auto Spline=[&](FVector A,FVector B,FVector C,float Bank) {
        auto& P=Add(TEXT("Bezier"),0,0,Bank);
        P.Path.Point[0]=A;P.Path.Point[1]=B;P.Path.Point[2]=C;
        P.Length=P.Path.Length();Distance+=P.Length;
    };
    auto Crest=[&](float Run,float Cross,float Z) {
        Spline({Run*.37,0,0},{Run*.63,Cross,Z},{Run,Cross,Z},0);
        Spline({Run*.37,0,0},{Run*.63,-Cross,-Z},{Run,-Cross,-Z},0);
    };
    Add(TEXT("Straight"),FMath::Min(Entry,Target*.62f));
    int Featured=0;
    while(Target-Distance>324&&Plan.Parts.Num()<85) {
        const float Space=Target-Distance-105;
        const float Choice=Road.FRand();
        const float Jump=FMath::Clamp(Pace*3.3f,168.f,258.f);
        const bool CanLaunch=!Slow&&Space>Jump+205;
        const float StuntChance=.138f*GenStunts+(Featured==0&&GenStunts?.13f:0.f);
        if(CanLaunch&&Choice<.092f*GenJumps) {
            Add(TEXT("Boost"),68);
            Add(TEXT("Jump"),Jump);
            Add(TEXT("Straight"),FMath::Clamp(Pace*3.1f,144.f,242.f));
            ++Featured;
        } else if(GenStunts&&Space>330&&Road.FRand()<StuntChance) {
            const int Kind=Slow?Road.RandRange(1,2):Featured==0&&Space>460?0:Road.RandRange(0,4+GenLevel);
            switch(Kind) {
            case 0:Add(TEXT("Boost"),63);Add(TEXT("Loop"),Road.FRandRange(289,384));break;
            case 1:Add(TEXT("Tube"),Road.FRandRange(210,330));break;
            case 2:Add(TEXT("Pipe"),Road.FRandRange(248,325));break;
            case 3:Add(TEXT("Wall"),422);break;
            case 4:Add(TEXT("Roll"),396);break;
            case 5:Add(TEXT("Drop"),218);break;
            case 6:Add(TEXT("Wall"),495);break;
            default:Add(TEXT("Roll"),450);break;
            }
            ++Featured;
        } else if(Space>365&&(GenAltitude||GenCircuit&&GenTurns)
                   &&(Road.FRand()<.2f*GenAltitude||GenCircuit&&Road.FRand()<GenTurns*.22f)) {
            const float Span=FMath::Min(Space*.5f,Road.FRandRange(225.f,344.f));
            const float Side=(Road.FRand()<.5f?-1:1)*FMath::Min(GenTurns*Span*.064f,GenCircuit?EndRadius*.46f:84.f);
            const float Rise=FMath::Min(GenAltitude*Span*.042f,Slow?12.f:46.f);
            Crest(Span,Side,Rise);
        } else if(!GenCircuit&&GenTurns) {
            float A=Road.FRandRange(16,24+GenTurns*18);
            A*=Direction>22?-1:Direction< -22?1:Road.FRand()<.5?-1:1;
            Direction+=A;
            const float Curve=FMath::Clamp(Radius*FMath::DegreesToRadians(FMath::Abs(A)),152.f,FMath::Min(572.f,Space));
            Add(TEXT("Curve"),Curve,A,FMath::Clamp(A*.47f,-34.f,34.f));
        } else if(GenTurns&&Space>=288) {
            const float Run=FMath::Min(Space*.5f,234.f);
            Crest(Run,Run*GenTurns*.055f,0);
        } else Add(Road.FRand()>.45f?TEXT("Tunnel"):TEXT("Straight"),FMath::Min(Space,Road.FRandRange(175,285)));
        if(Target-Distance>185)Add(TEXT("Straight"),Road.FRandRange(114,168));
    }
    if(Target-Distance>=35)Add(TEXT("Straight"),Target-Distance);
    if(GenCircuit) {
        const double R=EndRadius,K=R*.55228474983;
        for(int I=0;I<2;++I)Spline({K,0,0},{R,R-K,0},{R,R,0},12+GenTurns*5);
        const TArray<FPiece> First=Plan.Parts;
        Plan.Parts.Append(First);
    }
    TArray<FString> ChoicesPool;
    if(GenClassOnly) {
        for(const auto& Spec:Fleet)if(Spec.RaceClass==Car.RaceClass)ChoicesPool.Add(Spec.Id);
    } else ChoicesPool={TEXT("apex"),TEXT("arrow"),TEXT("rift"),TEXT("behemoth"),TEXT("rail"),TEXT("talon"),TEXT("nova"),TEXT("swerve"),TEXT("firefly")};
    int N=0,Since=0;
    FString Driven=Car.Id;
    for(int I=0;I<Plan.Parts.Num();++I) {
        auto& P=Plan.Parts[I];
        const bool Run=P.Type==TEXT("Straight");
        const bool Last=I==Plan.Parts.Num()-1;
        const bool Landing=I&&Plan.Parts[I-1].Type==TEXT("Jump");
        const bool Open=Run&&!Landing&&I>0&&!Last;
        if(GenShifts&&Since>=GenShifts&&Open&&ChoicesPool.Num()>1) {
            int Pick=Shifts.RandRange(0,ChoicesPool.Num()-1);
            if(ChoicesPool[Pick]==Driven)Pick=(Pick+1)%ChoicesPool.Num();
            P.Change=Driven=ChoicesPool[Pick];Since=0;
        }
        ++Since;
        const int Tint=Accent[GenTheme][I/3%2];
        P.Style.Edge=GenRails;
        if(GenNeon)P.Style.Neon=GenNeon==1?Tint+1:GenNeon-1;
        const bool BeforeLaunch=!Last&&(Plan.Parts[I+1].Type==TEXT("Boost")||Plan.Parts[I+1].Type==TEXT("Jump"));
        const bool Turn=P.Type==TEXT("Bezier")||P.Type==TEXT("Curve");
        if(!Landing&&!BeforeLaunch&&(Run||Turn||P.Type==TEXT("Tunnel"))) {
            const int Phase=(I/2+Seed%13)%6;
            switch(GenSurface){
            case 1:P.Style.Material=1;break;
            case 2:P.Style.Material=Phase<2?2:Phase==3?1:3;break;
            case 3:P.Style.Material=Open&&Phase%3==0?6:5;break;
            case 4:P.Style.Material=Turn?2:4;break;
            case 5:{constexpr int Mix[]={1,3,2,5,4,1};P.Style.Material=Mix[Phase];}break;
            case 6:P.Style.Material=6;break;
            default:break;
            }
        }
        auto Prop=[&](EProp Kind,float At,float Offset=0,float Size=1) {
            if(N>=252)return;
            auto& Item=P.Objects.AddDefaulted_GetRef();
            Item.Kind=Kind;Item.Along=At;Item.Side=Offset;Item.Color=Tint;Item.Scale=Size;++N;
        };
        if(GenDecor) {
            if(!I||Last||!P.Change.IsEmpty()||(Run&&I%5==0))Prop(EProp::Arch,Last?.82f:.15f);
            if(P.Type==TEXT("Jump"))Prop(EProp::Hoop,.39f,0,1.24f);
            if((Run||P.Type==TEXT("Bezier")||P.Type==TEXT("Curve"))&&GenDecor>=2) {
                for(float Sign:{-1.f,1.f}) {
                    Prop((I%2)?EProp::Beacon:EProp::Flags,.4f,Sign*(Width*.5f+.7f));
                    if(GenDecor==3)Prop(EProp::Beacon,.76f,Sign*(Width*.5f+.7f),.8f);
                }
            }
        }
        if(Open&&P.Change.IsEmpty()&&P.Length>=112&&Props.FRand()<GenHazards*.228f) {
            const float Sign=Props.FRand()>.5f?1:-1;
            const int Kind=Props.RandRange(0,Width>=16&&!Slow?GenLevel+1:1);
            if(Kind<=1)Prop(Kind?EProp::Divider:EProp::Box,.58f,Width*.31f*Sign,.83f);
            else if(Kind==2)Prop(EProp::Jet,.45f,Sign*.27f*Width,.82f);
            else {
                Prop(Kind==3?EProp::Pendulum:EProp::Rotor,.57f,0,.78f);
                if(P.Objects.Num()&&P.Objects.Last().Kind==(Kind==3?EProp::Pendulum:EProp::Rotor))P.Objects.Last().Rate=Sign*(.67f+.09f*GenLevel);
            }
        }
    }
    if(Driven!=Car.Id&&GenCircuit) {
        for(int I=Plan.Parts.Num()-3;I>0;--I) {
            auto& P=Plan.Parts[I];
            if(P.Type==TEXT("Straight")&&Plan.Parts[I-1].Type!=TEXT("Jump")){P.Change=Car.Id;break;}
        }
    }
    // Lift a themed route as one piece when the draft clips the island.
    float Rise=0;
    const auto Shape=Plan.Build();
    for(int I=0;I<Shape.Tiles.Num();I+=5) {
        const auto& P=Shape.Tiles[I].P;
        if(P.Z<460&&FMath::Abs(P.X)<5200&&FMath::Abs(P.Y)<5200)
            Rise=FMath::Max(Rise,float(Island.HeightAt(P.X,P.Y)+22.-P.Z));
    }
    Plan.Start.Z+=Rise;
    return Plan;
}
}
