#include "../Source/HellishFrontier/Public/HFVehicle.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

int main()
{
    using namespace HFVehicle;
    // Check wheel indexing, the conversion from artist coordinates and both
    // signs of body roll/pitch for all possible puncture combinations.
    for (int Mask=0; Mask<16; ++Mask)
    {
        double D[4];
        for (int I=0; I<4; ++I)
        {
            const auto At=ToStreet({I<2 ? -Track : Track, I%2 ? Back : Front, Hub});
            assert(AtWheel(ToCab(At.X,At.Y,At.Z))==I);
            D[I]=Mask & (1<<I) ? Drop : 0.;
        }
        const auto Pose=Attitude(D);
        const double Left=(D[0]+D[1])*.5, Right=(D[2]+D[3])*.5;
        assert(std::abs(Pose.Heave+Pose.Right*Track-Right)<1.e-8);
        assert(std::abs(Pose.Heave-Pose.Right*Track-Left)<1.e-8);
        assert(std::abs(Pose.Heave-Pose.Longitudinal*(Back-Front)/2-(D[0]+D[2])/2)<1.e-8);
    }
    // The tread reaches the road as the circular rim sinks with its hub.
    for (int Step=0; Step<=Steps; ++Step)
    {
        const double Centre=Hub-Step*Drop/Steps;
        const auto Tread=WheelVertex({.818,Front,.002},Step);
        const auto Rim=WheelVertex({.865,Front,Hub-.207},Step);
        assert(Centre+Tread.Z>=0. && Centre+Tread.Z<.005);
        assert(std::abs(Rim.Z+.207)<1.e-8);
        assert(Centre+Rim.Z>.02);
        if (Step==Steps) assert(Tread.X>.818-Track+.02);
    }
    for (int Rail=0; Rail<4; ++Rail)
    {
        for (double Side : {-1.,1.})
        {
            const FPoint Corner={.775*Side,.292,1.366+.2555*Side};
            assert(RearPanel(Corner));
            const auto Point=RearRail(Corner,Rail);
            const auto Cab=ToCab(Point.X,Point.Y,Point.Z);
            assert(std::abs(Cab.X)>.68349 || Cab.Z<1.16101 || Cab.Z>1.56299);
        }
    }
    std::puts("OK: suspension, tire profiles, rim clearance and rear glazing frame");
}
