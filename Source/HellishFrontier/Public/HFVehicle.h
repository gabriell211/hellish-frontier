#pragma once

// Dimensions in metres, from Art/pickup.py. In the cab frame X points right,
// Y towards the bed, and Z up. Both the editor and the runtime need this frame.
#include <cmath>

namespace HFVehicle
{
    enum EPart
    {
        Body, Windshield, RearWindow, MirrorL, MirrorR, LampL, LampR,
        TailL, TailR, Wheel, Count
    };
    constexpr const char* Names[] = {
        "PickupChassis","PickupFrontGlass","PickupRearGlass","PickupMirrorL","PickupMirrorR",
        "PickupLampL","PickupLampR","PickupTailL","PickupTailR","PickupWheel"
    };
    static_assert(sizeof(Names)/sizeof(Names[0])==Count);
    constexpr double X=-3.278, Y=10.8, Angle=.128;
    constexpr double Track=.736, Hub=.347, Front=-1.437, Back=1.298, Drop=.117;
    constexpr int Steps=20;
    constexpr float LeakSeconds=1.8f;

    struct FPoint { double X,Y,Z; };

    inline FPoint ToCab(double U,double V,double W)
    {
        const double C=std::cos(Angle), S=std::sin(Angle);
        return {(U-X)*C+(V-Y)*S,(V-Y)*C-(U-X)*S,W};
    }

    inline FPoint ToStreet(FPoint P)
    {
        const double C=std::cos(Angle), S=std::sin(Angle);
        return {X+P.X*C-P.Y*S,Y+P.Y*C+P.X*S,P.Z};
    }

    // Only these four cylinders contain wheel material. The same rubber is
    // also used on the dashboard, steering wheel, hoses, mud flaps and seals.
    inline int AtWheel(FPoint P)
    {
        const double Axle=P.Y<0 ? Front : Back;
        const double A=P.Y-Axle, B=P.Z-Hub;
        if (std::abs(P.X)<.619 || std::abs(P.X)>.935 || A*A+B*B>.361*.361) return -1;
        return (P.X<0 ? 0 : 2)+(P.Y<0 ? 0 : 1);
    }

    inline bool RearPanel(FPoint P)
    {
        return std::abs(std::abs(P.X)-.775)<.0001 &&
               std::abs(std::abs(P.Y-.328)-.036)<.0001 &&
               std::abs(std::abs(P.Z-1.366)-.2555)<.0001;
    }

    // The original model had an opaque box behind the rear glazing. Replace
    // it with four rails to leave a real opening, including in triangle queries.
    inline FPoint RearRail(FPoint P,int Rail)
    {
        constexpr double Half=.6835, Bottom=1.161, Top=1.563;
        if (Rail<2)
            P.X=Rail==0 ? (P.X<0 ? -.775 : -Half) : (P.X<0 ? Half : .775);
        else
        {
            P.X=P.X<0 ? -Half : Half;
            P.Z=Rail==2 ? (P.Z<1.366 ? 1.1105 : Bottom) : (P.Z<1.366 ? Top : 1.6215);
        }
        return ToStreet(P);
    }

    // The canonical right-front wheel is centred on its hub. Only the tread
    // and lower sidewall deform. Hub, rim, bolts and brake stay fully round.
    inline FPoint WheelVertex(FPoint P,int Step)
    {
        const double D=Drop*Step/Steps;
        const double A=P.Y-Front;
        const double B=P.Z-Hub;
        const double Radius=std::sqrt(A*A+B*B);
        const double Depth=P.Z-D;
        double Lateral=P.X-Track;
        if (Depth<.12 && Radius>.21)
        {
            // Raise the contact patch in hub space by the distance the hub
            // has sunk. Keep a thin curved sole to avoid coincident faces.
            const double Weight=std::fmin(1.,(.12-Depth)/.125);
            const double Bulge=.038*Weight*Weight*D/Drop;
            Lateral+=Bulge*std::tanh(Lateral/.065);
            const double Gap=Depth-.0005;
            const double Lift=(std::sqrt(Gap*Gap+.000034)-Gap)*.5;
            return {Lateral,A,B+Lift};
        }
        return {Lateral,A,B};
    }

    // Least-squares plane through four independently moving wheel centres.
    // The suspension absorbs diagonal error so the rigid chassis never twists.
    struct FAttitude { double Heave, Right, Longitudinal; };
    inline FAttitude Attitude(const double (&D)[4])
    {
        return { (D[0]+D[1]+D[2]+D[3])*.25,
                 (D[2]+D[3]-D[0]-D[1])/(4*Track),
                 (D[1]+D[3]-D[0]-D[2])/(2*(Back-Front)) };
    }
}
