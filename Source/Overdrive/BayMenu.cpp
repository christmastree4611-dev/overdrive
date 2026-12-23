#include "BayMenu.h"
#include "DashShared.h"
#include "RoomMenu.h"

namespace OD::Dash {
namespace {
FLinearColor Tint(uint32 RGB,float Opacity=1) {
    auto V=FLinearColor::FromSRGBColor(FColor(RGB>>16,(RGB>>8)&255,RGB&255));V.A=Opacity;return V;
}
const auto Water=Tint(0x56dbff),Night=Tint(0x070c14),Paper=Tint(0xf9fbff),Fog=Tint(0xc6d1dd);
void Hit(FPage& D,FSession& G,float X,float Y,float W,float H,int Id) {
    G.Buttons.Add({FVector2D(X,Y)*D.Scale,FVector2D(X+W,Y+H)*D.Scale,Id});
}
void Arrow(FPage& D,float X,float Y,int Side,FLinearColor C,bool Up=false) {
    for(int S:{-1,1})D.Line(X+(Up?S*5:-Side*2),Y+(Up?-Side*2:S*5),X+(Up?0:Side*3),Y+(Up?Side*3:0),C,2);
}
// The banner is drawn at the user's viewport resolution. Distant headlands,
// bridge cables and the deck share one illustrated horizon across menus.
void Banner(FPage& D,float L,float T,float W,bool London) {
    const auto Flame=Tint(0xff552c),Rim=Tint(0xffac5b),Ocean=Tint(0x064478),Blue=Tint(0x117dc4);
    for(int I=0;I<29;++I) {
        float U=I/28.f;
        D.Box(L,T+4*I,W,4.3,FMath::Lerp(Tint(0x02295c),Blue,U));
    }
    const float R=L+W,Y=T+75;
    for(int I=-32;I<32;++I) {
        const float X=FMath::Sqrt(float(1024-I*I));
        D.Box(R-77-X,Y-19+I,2*X,1.3,FMath::Lerp(Tint(0xffefbf),Tint(0xff9d5b),(I+32)/64.f));
    }
    for(int I=0;I<126;++I) {
        const float U=I/126.f;
        const float H=7+6*FMath::Sin(U*21)+5*FMath::Sin(U*43)+12*U;
        D.Box(L+U*W,Y-H+5,W/126+.5,H+1,Ocean);
    }
    D.Box(L,Y+5,W,32,Tint(0x02315e));
    for(int I=0;I<40;++I) {
        const float X=R-147+((I*37)%122);
        D.Box(X,Y+7+I%23,3+(I*7)%16,1.15,I%7==0?Rim:Blue);
    }
    if(London) {
        const auto Stone=Tint(0xffd89f),Slate=Tint(0x04243e),Steel=Tint(0x4cd6eb);
        // Tower Bridge, with its twin piers and high walkway over the river.
        D.Box(R-126,Y-35,88,8,Stone);
        D.Box(R-126,Y-28,88,3,Slate);
        for(int J=0;J<14;++J)D.Box(R-123+6*J,Y-34,3,5,Ocean);
        for(float X:{R-125,R-44}) {
            const float S=X<R-80?-1.f:1.f;
            for(int I=0;I<16;++I) {
                const float P=I/16.f,U=(I+1)/16.f;
                const float H=Y+6-36*(1-P)*(1-P);
                D.Line(X+S*40*P,H,X+S*40*U,Y+6-36*(1-U)*(1-U),Steel,2.8);
                if(I%3==0)D.Line(X+S*40*P,H,X+S*40*P,Y+7,Steel,1);
            }
            D.Box(X-12,Y-40,24,54,Stone);
            D.Box(X-9,Y-14,18,22,Ocean);
            D.Box(X-15,Y+11,30,6,Slate);
            for(int J:{-1,1}) {
                const float A=X+J*9;
                D.Box(A-4,Y-44,8,55,Stone);
                for(int I=0;I<13;++I)D.Box(A-I*.42,Y-57+I,I*.84+.5,1.2,Slate);
                for(int I=0;I<5;++I)D.Box(A-1.6,Y-40+I*10,3.2,6,Ocean);
                D.Line(A,Y-57,A,Y-61,Stone,1);
            }
            for(int I=0;I<2;++I)D.Box(X-14,Y-34+I*17,28,2,Slate);
        }
        D.Box(R-172,Y+6,172,4,Steel);
        D.Box(R-172,Y+9,172,2,Slate);
    } else {
        auto Tower=[&](float X,float B,float Size) {
            for(int J:{-1,1}) {
                D.Box(X+J*6*Size-2*Size,B-69*Size,4*Size,90*Size,Flame);
                D.Box(X+J*6*Size-2*Size,B-69*Size,Size,90*Size,Rim);
                D.Box(X+J*6*Size-2*Size,B-71*Size,3*Size,3*Size,Paper);
            }
            for(int I=0;I<4;++I)D.Box(X-7*Size,B-(66-I*17)*Size,14*Size,3*Size,Flame);
            D.Box(X-10*Size,B+16*Size,20*Size,6*Size,Tint(0xb82c26));
        };
        const float A=R-122,B=R-34;
        auto Wire=[&](float X) {
            const float U=(X-A)/88;
            return U<0?Y-27+(-U)*36:U>1?Y-62+(U-1)*118:Y-27-35*U+88*U*(1-U);
        };
        for(int I=0;I<52;++I) {
            const float X=R-156+3*I;
            D.Line(X,Wire(X),X+3,Wire(X+3),Flame,1.8);
            if(!(I%2))D.Line(X,Wire(X),X,Y+(R-X)*.074,Flame,1);
        }
        Tower(A,Y+9,.53f);Tower(B,Y+5,1.f);
        D.Line(R-189,Y+15,R,Y+2,Tint(0x812432),6);
        D.Line(R-189,Y+12,R,Y-1,Flame,4);
        D.Line(R-188,Y+10,R,Y-3,Rim,1.4);
    }
    for(int I=0;I<4;++I) {
        float X=R-168+I*15,Z=T+17+(I*17)%15;
        D.Line(X-4,Z,X,Z+2,Paper,1);D.Line(X,Z+2,X+4,Z-.8,Paper,1);
    }
    D.Text(TEXT("OVERDRIVE"),L+21,T+28,55,Tint(0x031d39),0,W-183);
    D.Text(TEXT("OVERDRIVE"),L+19,T+25,55,Paper,0,W-183);
    for(int I=0;I<3;++I)D.Line(L+22+I*9,T+90,L+28+I*9,T+82,I==2?Flame:Water,5);
    D.Text(London?TEXT("L O N D O N"):TEXT("B A Y    A R E A"),L+58,T+78,15,Paper);
}
bool Selector(const FSession& G,int Row) {
    switch(G.Screen) {
    case EScreen::Home:return Row==0&&!G.Me().V.Sea()&&!G.Me().V.Air();
    case EScreen::Network:return G.Hosting&&Row==3;
    case EScreen::Settings:return true;
    case EScreen::Garage:return Row>0;
    case EScreen::Help:return Row==2;
    case EScreen::Setup:return Row>1&&G.Values[Row]!=TEXT("Sprint")&&G.Rows[Row]!=TEXT("Required stops");
    case EScreen::Creator:return true;
    default:return false;
    }
}
FString Footnote(const FSession& G) {
    if(G.Screen==EScreen::Home) {
        static const TCHAR* Info[]={
            TEXT("Pick a starting point and explore the open world."),
            TEXT("Choose a race or search by title and vehicle."),
            TEXT("Browse cars, bikes, aircraft and boats."),
            TEXT("Compete across a series of events for the crown."),
            TEXT("Customise your vehicle and save tuning setups."),
            TEXT("Build a stunt track or plot a route on the map."),
            TEXT("Host a room or enter a friend's code."),
            TEXT("Adjust your camera, driving aids and audio."),
            TEXT("View controls and customise your bindings."),
            TEXT("Watch your most recently recorded race."),
            TEXT("Close Overdrive and return to the desktop.")};
        if(G.Cursor>=0&&G.Cursor<int(UE_ARRAY_COUNT(Info)))return Info[G.Cursor];
    }
    if(G.Screen==EScreen::Network) {
        if(G.RoomPending)return TEXT("Cancel to return to multiplayer.");
        if(G.Typing&&G.NetworkField==1)return G.OnPad?TEXT("D-pad   Move     A   Pick     X   Delete     B   Cancel"):TEXT("Type the code or pick letters on the keypad.");
        if(G.Typing)return G.OnPad?TEXT("D-pad   Edit      X   Delete      A   Save"):TEXT("Type a name, then press Enter to save.");
        if(G.Online&&G.Hosting) {
            if(G.Cursor==3)return TEXT("Use left and right to choose a track slot.");
            if(G.Cursor==4)return TEXT("Copy the code to share with friends.");
            if(G.Cursor==6)return TEXT("Closing the room disconnects everyone.");
        }
        if(!G.Online&&G.Cursor==1)return G.OnPad?TEXT("A   Open keypad"):TEXT("Enter   Open keypad      Ctrl + V   Paste code");
    }
    if(G.Rows.IsValidIndex(G.Cursor)) {
        if(G.Rows[G.Cursor]==TEXT("Repair vehicle"))return TEXT("Restore the body, tyres and engine here.");
        if(G.Rows[G.Cursor]==TEXT("Invert camera Y"))return TEXT("Reverse vertical camera movement. Flight controls are separate.");
    }
    if(G.Screen==EScreen::Events)return G.OnPad?TEXT("X   Edit a copy      Y   Reload imports"):TEXT("L   Long races       E   Edit a copy       I   Reload imports");
    if(G.Screen==EScreen::Fleet)return G.OnPad?TEXT("X   Favourite     RS   Orbit     Triggers   Jump"):TEXT("F   Favourite      Q / E   Orbit      PgUp / PgDn   Jump");
    return {};
}
}
void RoomPanel(FPage& D,FSession& G,float X,float Y) {
    const bool Editing=G.Typing&&G.NetworkField==1;
    const bool Alias=G.Typing&&G.NetworkField==4;
    const bool Ready=G.Online&&!G.RoomPending;
    const float L=X+30,R=X+601;
    D.Box(X,Y,631,G.RoomPending?184:Ready?484:Editing?476:249,Panel);
    D.Box(X,Y,631,4,G.RoomPending?Lemon:Ready?Mint:Water);
    auto Button=[&](float Left,float At,float Width,const TCHAR* Label,int Id,bool Selected) {
        D.Box(Left,At,Width,42,Selected?Water:Tint(0x263b51));
        D.Text(Label,Left+Width*.5f,At+10,21,Selected?Night:Paper,.5f,Width-8);
        Hit(D,G,Left,At,Width,42,Id);
    };
    if(G.RoomPending) {
        D.Text(G.Hosting?TEXT("Opening room"):TEXT("Joining room"),L,Y+28,34,White);
        D.Text(G.RoomStatus,L,Y+81,21,Ash,0,570);
        D.Box(L,Y+137,570,4,Dim(White,.14));
        D.Box(L+225*(1+FMath::Sin(G.Total*3.f)),Y+137,120,4,Lemon);
        return;
    }
    if(Ready) {
        D.Text(G.Hosting?TEXT("YOUR ROOM CODE"):TEXT("IN A PRIVATE ROOM"),L,Y+26,18,Mint);
        D.Text(Num(G.NetSize())+TEXT(" / 16 DRIVERS"),R,Y+26,18,Paper,1);
        if(G.Hosting) {
            D.Text(RoomMenu::Format(G.RoomCode),L,Y+54,55,Paper,0,363);
            Button(R-178,Y+62,178,G.OnPad?TEXT("Copy code"):TEXT("Ctrl + C    Copy"),4,true);
        } else D.Text(G.SeatName(0)+TEXT("'s room"),L,Y+56,38,Paper,0,570);
        D.Text(G.Race?TEXT("Race in progress"):G.Hosting?TEXT("Share the code privately, then select a race."):TEXT("The host chooses the race."),L,Y+123,20,Fog,0,568);
        D.Box(L,Y+163,570,1,Dim(White,.22));
        for(int I=0;I<G.NetSize();++I) {
            const float Left=L+293*(I/8),At=Y+183+35*(I%8);
            const bool Local=I==(G.Hosting?0:G.Me().NetSlot);
            if(Local)D.Box(Left-6,At-3,283,28,Dim(Water,.1f));
            D.Text(G.SeatName(I),Left,At,21,Local?Water:Paper,0,179);
            const int Ping=G.Latency(I);
            D.Text(!I?FString(TEXT("HOST")):Ping?Num(Ping)+TEXT(" ms"):FString(TEXT("...")),Left+266,At+2,17,Ping>125?Hot:Mint,1,75);
        }
        return;
    }
    if(Editing) {
        const bool Full=G.FieldValue.Len()==8;
        D.Text(TEXT("Enter room code"),L,Y+24,32,Paper);
        D.Text(Num(G.FieldValue.Len())+TEXT(" / 8"),R,Y+30,21,Full?Mint:Ash,1);
        for(int I=0;I<8;++I) {
            const float Left=L+69*I+(I>=4?24:0);
            const bool Set=I<G.FieldValue.Len(),Next=I==G.FieldValue.Len();
            D.Box(Left,Y+76,63,62,Tint(0x06101d));
            if(Set)D.Text(FString::Chr(G.FieldValue[I]),Left+31.5f,Y+85,41,Paper,.5f);
            D.Box(Left,Y+135,63,3,Full?Mint:Next?Water:Dim(White,.24f));
        }
        D.Box(L+277,Y+106,15,3,Fog);
        if(!G.RoomStatus.IsEmpty())D.Text(G.RoomStatus,L,Y+151,19,Lemon,0,570);
        else D.Text(Full?(G.OnPad?TEXT("Press A to join."):TEXT("Press Enter to join.")):G.OnPad?TEXT("Move with the D-pad and press A to pick a character."):TEXT("Type, paste or click the characters below."),L,Y+151,19,Full?Mint:Fog,0,570);
        for(int I=0;I<RoomMenu::Count;++I) {
            const int Id=RoomMenu::FirstKey-I;
            const TCHAR Glyph[]={RoomMenu::Keys[I],0};
            Button(L+72*(I%RoomMenu::Columns),Y+188+48*(I/RoomMenu::Columns),66,Glyph,Id,G.Hover==Id&&!Full);
        }
        Button(L,Y+399,150,G.OnPad?TEXT("Y    Paste"):TEXT("Paste"),RoomMenu::Paste,false);
        Button(L+156,Y+399,150,G.OnPad?TEXT("X    Delete"):TEXT("Delete"),RoomMenu::Erase,false);
        Button(L+312,Y+399,258,G.OnPad?TEXT("A    Join"):TEXT("Join"),-11,Full);
        return;
    }
    const bool Naming=G.Cursor==2;
    const bool Joining=G.Cursor==1;
    D.Text(Naming?TEXT("DRIVER PROFILE"):TEXT("PRIVATE ROOM"),L,Y+26,18,Water);
    if(!Naming)D.Text(TEXT("UP TO 16 DRIVERS"),R,Y+26,18,Fog,1);
    D.Text(Naming?TEXT("Driver name"):Joining?TEXT("Join with code"):TEXT("Host a room"),L,Y+62,36,Paper);
    if(Alias) {
        D.Box(L,Y+118,570,52,G.ReplaceField?Water:Night);
        D.Text(G.FieldValue+TEXT("_"),L+12,Y+130,28,G.ReplaceField?Night:White,0,544);
        D.Text(G.OnPad?TEXT("Up or down changes the letter. Right adds a character."):TEXT("Use up to 16 characters. Leave blank for an automatic name."),L,Y+190,19,Ash,0,570);
        return;
    }
    D.Text(Naming?TEXT("Other drivers see this name in the room and during races."):
        Joining?TEXT("Get the eight-character code from your host."):TEXT("Host to get a code you can share with friends."),L,Y+121,22,Paper,0,570);
    D.Text(Naming?TEXT("You can change it before joining a room."):
        Joining?TEXT("Enter the code before the race starts."):TEXT("Drive together or start a race once everyone joins."),L,Y+153,21,Fog,0,570);
    if(!G.RoomStatus.IsEmpty())D.Text(G.RoomStatus,L,Y+201,20,Lemon,0,570);
    else if(!Naming)D.Text(TEXT("Everyone needs the same game version."),L,Y+201,18,Water);
}
float BayMenuHeader(FPage& D,FSession& G,float L,float Top,float Width) {
    D.Box(0,0,D.W,D.Ht,Dim(Night,.065f));
    Banner(D,L,Top,Width,G.Screen==EScreen::Events?G.Group==11:G.Departure==1);
    static const TCHAR* Titles[]={TEXT(""),TEXT("Main menu"),TEXT("Race browser"),TEXT("Vehicles"),TEXT("Race setup"),TEXT("Options"),TEXT("Garage"),TEXT("Track creator"),TEXT("World map"),TEXT("Results"),TEXT("Paused"),TEXT("Controls"),TEXT("Multiplayer"),TEXT("Replay"),TEXT("Bindings"),TEXT("Race lobby"),TEXT("Spectate"),TEXT("Championships")};
    const float Strip=Top+112;
    D.Box(L,Strip,Width,35,Night);
    D.Text(FString(Titles[int(G.Screen)]).ToUpper(),L+15,Strip+7,20,Water,0,Width-140);
    D.Text(FString::Printf(TEXT("%d / %d"),G.Rows.IsEmpty()?0:G.Cursor+1,G.Rows.Num()),L+Width-15,Strip+8,18,Paper,1);
    float Y=Strip+35;
    if(G.Screen==EScreen::Events||G.Screen==EScreen::Fleet||G.Screen==EScreen::Map) {
        const bool Map=G.Screen==EScreen::Map;
        const bool Search=!Map&&(G.FocusSearch||!G.SearchText.IsEmpty());
        float Span=Map?Width:Width-(Search?227:146);
        D.Box(L,Y,Span,39,Tint(0x13293d,.96));
        for(int I:{-1,1})Arrow(D,L+Span*.5f+I*(Span*.5f-18),Y+19,I,Paper);
        D.Text(Search?Num(G.Rows.Num())+TEXT(" matches"):G.FilterLabel(),L+Span*.5f,Y+9,21,Paper,.5,Span-74);
        Hit(D,G,L,Y,39,39,-2);Hit(D,G,L+39,Y,Span-39,39,-3);
        if(!Map) {
            D.Box(L+Span,Y,Width-Span,39,G.FocusSearch?Water:Tint(0x101925,.98));
            D.Text(Search?G.SearchText+(G.FocusSearch?TEXT("_"):TEXT("")):FString(G.OnPad?TEXT("LS   Search"):TEXT("Tab   Search")),L+(Width+Span)*.5f,Y+10,19,G.FocusSearch?Night:Water,.5,Width-Span-20);
            Hit(D,G,L+Span,Y,Width-Span,39,-5);
        }
        Y+=39;
        if(G.Rows.IsEmpty()){
            D.Box(L,Y,Width,50,Panel);D.Text(TEXT("No matches. Change the search or press Back."),L+14,Y+15,19,Paper,0,Width-28);
            Y+=50;
        }
    }
    return Y;
}
void BayMenuRows(FPage& D,FSession& G,float L,float Y,float Width) {
    const auto Page=G.Screen;
    const bool Home=Page==EScreen::Home;
    const bool Results=Page==EScreen::Results;
    const int Visible=Home?11:Results?8:11;
    const int Start=FMath::Clamp(G.Cursor-Visible/2,0,FMath::Max(0,G.Rows.Num()-Visible));
    const float Step=Results?39:43;
    const float Right=L+Width;
    for(int I=Start;I<FMath::Min(G.Rows.Num(),Start+Visible);++I) {
        const bool Focus=G.Cursor==I;
        const auto Face=Focus?Night:Paper;
        const auto Value=Focus?Night:Fog;
        const auto& Label=G.Rows[I];const auto& V=G.Values[I];
        D.Box(L,Y,Width,Step,Focus?Paper:Dim(Night,.864));
        if(Focus)D.Box(L,Y,4,Step,Water);
        const bool Check=V==TEXT("On")||V==TEXT("Off");
        const bool Cycle=Focus&&!Check&&Selector(G,I)&&!V.IsEmpty();
        const bool More=(Home&&I>0&&I<10)||Page==EScreen::Pause||Page==EScreen::Results;
        const float End=Right-(More?36:16);
        const float Centre=Y+Step*.5;
        if(More)Arrow(D,Right-18,Centre,1,Value);
        D.Text(Label,L+16,Centre-11,Focus?23:22,Face,0,V.IsEmpty()?Width-64:Width*.56f);
        if(Check) {
            const float X=Right-28;
            D.Box(X-10,Centre-10,20,20,Value);D.Box(X-8,Centre-8,16,16,Focus?Paper:Night);
            if(V==TEXT("On")){D.Line(X-6,Centre,X-1,Centre+5,Value,2.5);D.Line(X-1,Centre+5,X+6,Centre-5,Value,2.5);}
        } else if(Cycle) {
            const float Span=FMath::Clamp(V.Len()*10.f+42.f,85.f,Width*.43f);
            Arrow(D,End-Span+12,Centre,-1,Face);Arrow(D,End-4,Centre,1,Face);
            Hit(D,G,End-Span-5,Y,37,Step,-8);Hit(D,G,End-18,Y,34,Step,-9);
            D.Text(V,End-Span*.5+4,Centre-10,20,Face,.5,Span-38);
        } else D.Text(V,End,Centre-10,20,Value,1,Width*.36);
        Hit(D,G,L,Y,Width,Step,I);
        Y+=Step;
    }
    if(G.Rows.Num()>Visible) {
        D.Box(L,Y,Width,27,Night);
        for(int S:{-1,1})Arrow(D,L+Width*.5f,Y+13+S*5,S,Paper,true);
        Hit(D,G,L,Y,Width,13,-6);Hit(D,G,L,Y+13,Width,14,-7);Y+=27;
    }
    FString Help=Footnote(G);
    if(G.FocusSearch)Help=G.OnPad?TEXT("D-pad   Letters      X   Delete      A   Apply"):TEXT("Type to filter    Enter   Apply    Esc   Cancel");
    if(!Help.IsEmpty()) {
        D.Box(L,Y+5,Width,41,Dim(Night,.93f));
        D.Text(Help,L+15,Y+16,18,Paper,0,Width-30);
        if(Page==EScreen::Fleet&&!G.FocusSearch&&G.Rows.Num())Hit(D,G,L,Y+5,117,41,-4);
    }
    const float Base=D.Ht-55;
    float X=L;
    auto Key=[&](const TCHAR* K,const TCHAR* Caption,float Size,float Label,int ID) {
        D.Box(X,Base,Size+Label+18,34,Dim(Night,.90f));
        D.Box(X+6,Base+6,Size,22,Paper);
        D.Text(K,X+6+Size*.5f,Base+9,16,Night,.5,Size-4);
        D.Text(Caption,X+Size+14,Base+8,17,Paper);
        if(ID!=0)Hit(D,G,X,Base,Size+Label+18,34,ID);
        X+=Size+Label+22;
    };
    if(Page==EScreen::Network&&G.Typing) {
        const bool Code=G.NetworkField==1;
        const bool Pick=Code&&G.OnPad&&G.FieldValue.Len()<8;
        Key(G.OnPad?TEXT("A"):TEXT("Enter"),Pick?TEXT("Pick"):Code?TEXT("Join"):TEXT("Save"),G.OnPad?24:47,54,-11);
        Key(G.OnPad?TEXT("B"):TEXT("Esc"),TEXT("Cancel"),G.OnPad?24:36,62,-10);
        if(Code){
            Key(G.OnPad?TEXT("Y"):TEXT("Ctrl + V"),TEXT("Paste"),G.OnPad?24:66,54,RoomMenu::Paste);
            Key(G.OnPad?TEXT("X"):TEXT("Backspace"),TEXT("Delete"),G.OnPad?24:85,62,RoomMenu::Erase);
        }
        return;
    }
    Key(G.OnPad?TEXT("A"):TEXT("Enter"),TEXT("Select"),G.OnPad?24:47,56,-11);
    if(!Home)Key(G.OnPad?TEXT("B"):TEXT("Esc"),TEXT("Back"),G.OnPad?24:36,44,-10);
    Key(G.OnPad?TEXT("D-pad"):TEXT("W S"),TEXT("Navigate"),G.OnPad?52:39,76,0);
    if(Home||Page==EScreen::Fleet||Page==EScreen::Map||Page==EScreen::Events||Page==EScreen::Setup||Page==EScreen::Settings||Page==EScreen::Garage)
        Key(G.OnPad?TEXT("L / R"):TEXT("A D"),Page==EScreen::Events||Page==EScreen::Fleet?TEXT("Filter"):TEXT("Change"),44,66,0);
    if((Home&&G.Departure==1)||(Page==EScreen::Events&&G.Group==11)||Page==EScreen::Map) {
        const float Credits=FMath::Min(555.f,D.W-L-X-12);
        if(Credits>0) {
            D.Box(D.W-L-Credits,Base,Credits,34,Dim(Night,.85f));
            D.Text(TEXT("Contains Ordnance Survey data \u00a9 Crown copyright and database right 2026"),D.W-L-10,Base+9,16,Paper,1,Credits-20);
        }
    }
}
}
