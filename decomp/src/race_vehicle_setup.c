/* Complete Windows setup entry; original filename and TU boundaries unknown. */
#include "race_vehicle_setup.h"
#include "race.h"
#include "platform.h"
#include "race_ghost_motion.h"
#include "race_object_state.h"
#include "race_vehicle_object_update.h"
#include "race_gear_selection.h"
#include "race_ai_setup.h"
#include "race_torque_builder.h"
#include "track_placements.h"
#include "mem.h"
#include "log.h"
#include "crt_float_to_integer.h"
#include "crt_exit.h"
extern int32_t g_TrackSplineCount;
extern int32_t g_racePowertrainParameters[12][3][8];
int32_t g_raceSetupModelMass[11]={500,570,750,570,600,1000,1000,500,1000,600,500};
const double g_raceSetupHalfPi=1.5707963267949;
const double g_raceSetupGridDistance=-200.0;
const double g_raceSetupAngleScale=10.0;
const double g_raceSetupSectionScale=4.0;
const double g_raceSetupDegrees=57.295779513082195;
const double g_raceSetupWorldScale=0.04596;
const double g_raceSetupFrontScale=1.5;
const double g_raceSetupRearScale=2.0;
const double g_raceSetupBoundsScale=1.1;
const double g_raceSetupCameraBoundsScale=0.050556000000000004;
char g_raceSetupMissingCar[]="DIDN'T FOUND CAR %d!!\n";
char g_raceSetupMissingWheel[]="DIDN'T FOUND WHEEL %d ON CAR %d!!\n";
char g_raceSetupWheelMemory[]="TOO LITTLE WHEEL MSH MEMORY!!\n";
typedef union RaceSetupDoubleWords {double value;uint32_t word[2];} RaceSetupDoubleWords;
typedef char RaceSetupDouble8[(sizeof(RaceSetupDoubleWords)==8)?1:-1];
/* VC4.2 has no extended C scalar. The local numeric x87 spill views below
 * preserve register precision; they contain values, never instruction bytes. */
typedef char RaceSetupLongDouble8[(sizeof(long double)==8)?1:-1];
#define PLC32(o) (*(volatile int32_t *)((uint8_t *)g_trackCarsPlacements+(uint32_t)(o)))
#define PLAYER32(o) (*(volatile int32_t *)(g_pGamePlayers+(uint32_t)(o)))
#define R32(o) (*(volatile uint32_t *)(g_pGameRacerStates+racer_offset+(uint32_t)(o)))
#define RD(o) (*(volatile double *)(g_pGameRacerStates+racer_offset+(uint32_t)(o)))
#define CD(o) (*(volatile double *)(g_pVehicleCameraStates+camera_offset+(uint32_t)(o)))
#define RPAIR(o,l,h) do {words=(volatile uint32_t *)(g_pGameRacerStates+racer_offset+(o));words[0]=(l);words[1]=(h);}while(0)
#define RPOSITION(o,v) do {pair.value=(v);words=(volatile uint32_t *)(g_pGameRacerStates+racer_offset+(o));words[1]=pair.word[1];words[0]=pair.word[0];}while(0)
#define CPAIR(o,l,h) do {words=(volatile uint32_t *)(g_pVehicleCameraStates+camera_offset+(o));words[0]=(l);words[1]=(h);}while(0)
#define ABS32(v) ((int32_t)(((uint32_t)(v)^(uint32_t)((int32_t)(v)>>31))-(uint32_t)((int32_t)(v)>>31)))

/* @original sub_0041D190 (IGN_WIN.EXE @ 0x0041D190, original source unknown) */
void sub_0041D190(void)
{
    int32_t rear_extent[11],front_extent[11];
    int32_t model,tag,body_index,body_offset,wheel,scan,scan_offset,found_body,found_wheel;
    int32_t maximum,remaining,j,row,parameter_model,vertex_count,ix,iy,iz,grid_row,longitudinal,lateral;
    int32_t min_x,max_x,min_z,max_z,converted,divisor;
    volatile int32_t wheel_maximum;
    uint32_t racer_offset,camera_offset,player_offset;
    volatile int32_t *mesh,*vertex,*copy,*player;
    volatile uint32_t *words,*projection,*shadow;
    volatile uint8_t *racer;
    int32_t *parameters;
    uint8_t *road;
    volatile int32_t *placement;
    RaceSetupDoubleWords pair;
    double world_x,world_y,world_z,heading,angle_argument,position_x,position_z;
    double bound_min_x,bound_min_z,bound_max_x,bound_max_z;
    unsigned char cosine[10],sine[10];

    g_pGameRacerStates=(uint8_t *)Mem_Calloc(g_variable55307C,(uint32_t)g_NumRacers*0x484cu);
    g_variable494980=(int32_t)((uint32_t)g_variable494980+(uint32_t)g_NumRacers*0x484cu);
    if(g_pGameRacerStates==0)Mem_FatalOutOfMemory();
    g_pRaceWheelModelGeometry563DA4=(volatile RaceWheelModelGeometry *)Mem_Calloc(g_variable55307C,0x210u);
    /* The original accounts by live racer count for this fixed528-byte request. */
    g_variable494980=(int32_t)((uint32_t)g_variable494980+(uint32_t)g_NumRacers*0x30u);
    if(g_pRaceWheelModelGeometry563DA4==0)Mem_FatalOutOfMemory();
    g_pVehicleCameraStates=(uint8_t *)Mem_Calloc(g_variable55307C,(uint32_t)g_NumRacers*0x1d0u);
    g_variable494980=(int32_t)((uint32_t)g_variable494980+(uint32_t)g_NumRacers*0x1d0u);
    if(g_pVehicleCameraStates==0)Mem_FatalOutOfMemory();
    sub_004196A0();
    model=0;tag=0;
    do {
        found_body=0;body_index=0;body_offset=0;
        if(PLC32(0)>0)do {
            if(PLC32(body_offset+8)==tag) {
                found_body=1;
                g_ghostCarModels5DB000[model]=(const volatile LisaObjectMesh *)(g_pCarsMSH+(uint32_t)PLC32(body_offset+4));
                mesh=(volatile int32_t *)(g_pCarsMSH+(uint32_t)PLC32(body_offset+4));
                maximum=-1000;remaining=mesh[0];vertex=mesh+3;
                if(remaining>0)do {vertex_count=*vertex;if(maximum<vertex_count)maximum=vertex_count;vertex+=3;}while(--remaining!=0);
                j=0;vertex=mesh+3;
                if(mesh[0]>0)do {*vertex=(int32_t)((uint32_t)*vertex-(uint32_t)maximum);vertex+=3;++j;}while(j<mesh[0]);
                if(g_gameStateArray54F920[0]==1) {
                    j=0;vertex=mesh+3;
                    if(mesh[0]>0)do {*vertex=(int32_t)((uint32_t)*vertex*3u);vertex+=3;++j;}while(j<mesh[0]);
                }
                wheel=0;
                do {
                    found_wheel=0;scan=0;scan_offset=0;
                    if(PLC32(0)>0)do {
                        if((int32_t)((uint32_t)PLC32(scan_offset+8)-(uint32_t)wheel-(uint32_t)tag)==1) {
                            found_wheel=1;
                            g_ghostWheelModels552E60[model][wheel]=(volatile LisaObjectMesh *)(g_pCarsMSH+(uint32_t)PLC32(scan_offset+4));
                            mesh=(volatile int32_t *)(g_pCarsMSH+(uint32_t)PLC32(scan_offset+4));
                            if((int32_t)((uint32_t)mesh[1]*11u+(uint32_t)mesh[0]*3u+2u)>520) {
                                Log_Printf(g_raceSetupWheelMemory);exit(1);
                            }
                            wheel_maximum=-1000;
                            g_ghostWheelOffsetX5533B0[model][wheel]=(int32_t)((uint32_t)PLC32(scan_offset+12)-(uint32_t)PLC32(body_offset+12));
                            g_ghostWheelOffsetZ553300[model][wheel]=(int32_t)((uint32_t)PLC32(scan_offset+20)-(uint32_t)PLC32(body_offset+20));
                            remaining=mesh[0];vertex=mesh+4;
                            if(remaining>0)do {vertex_count=*vertex;if(wheel_maximum<vertex_count)wheel_maximum=vertex_count;vertex+=3;}while(--remaining!=0);
                        }
                        scan_offset+=20;++scan;
                    }while(scan<PLC32(0));
                    /* Original publishes these even before the missing-wheel exit. */
                    maximum=g_ghostWheelOffsetX5533B0[model][2];rear_extent[model]=ABS32(maximum);
                    maximum=g_ghostWheelOffsetX5533B0[model][0];front_extent[model]=ABS32(maximum);
                    g_pRaceWheelModelGeometry563DA4[model*4+wheel].vertex_count=mesh[0];
                    maximum=wheel_maximum;
                    g_pRaceWheelModelGeometry563DA4[model*4+wheel].unclassified_04=ABS32(maximum);
                    maximum=g_ghostWheelOffsetZ553300[model][wheel];
                    g_pRaceWheelModelGeometry563DA4[model*4+wheel].unclassified_08=ABS32(maximum);
                    if(!found_wheel){Log_Printf(g_raceSetupMissingWheel,wheel,PLAYER32(model*76));exit(1);}
                    ++wheel;
                }while(wheel<4);
                parameter_model=PLAYER32(model*76+4)==1?11:model;
                row=0;
                do {
                    parameters=g_racePowertrainParameters[parameter_model][row];
                    sub_00411DC0(parameters[0],parameters[1],parameters[2],parameters[3],parameters[4],parameters[5],parameters[6],(int16_t)parameters[7],g_raceTorqueCurves[model][row]);
                }while(++row<3);
            }
            body_offset+=20;++body_index;
        }while(body_index<PLC32(0));
        if(!found_body){Log_Printf(g_raceSetupMissingCar,PLAYER32(model*76));exit(1);}
        ++model;tag+=10;
    }while(tag<110);

    if(g_NumRacers>0) {
        copy=(volatile int32_t *)(void *)g_raceWheelGeometryScratch;
        player=(volatile int32_t *)(void *)g_pGamePlayers;remaining=g_NumRacers;
        do {
            wheel=0;
            do {
                scan=0;scan_offset=0;
                if(PLC32(0)>0)do {
                    if((int32_t)((uint32_t)*player*10u-(uint32_t)PLC32(scan_offset+8)+(uint32_t)wheel)==-1) {
                        mesh=(volatile int32_t *)(g_pCarsMSH+(uint32_t)PLC32(scan_offset+4));
                        j=0;
                        if((int32_t)((uint32_t)mesh[0]*3u+(uint32_t)mesh[1]*11u+2u)>0)do {
                            copy[j]=mesh[j];++j;
                        }while(j<(int32_t)((uint32_t)mesh[0]*3u+(uint32_t)mesh[1]*11u+2u));
                        j=0;vertex=copy+2;
                        if(mesh[0]>0)do {
                            vertex[0]=(int32_t)((uint32_t)vertex[0]+(uint32_t)g_ghostWheelOffsetX5533B0[*player][wheel]);
                            vertex[2]=(int32_t)((uint32_t)vertex[2]+(uint32_t)g_ghostWheelOffsetZ553300[*player][wheel]);
                            vertex+=3;++j;
                        }while(j<mesh[0]);
                    }
                    scan_offset+=20;++scan;
                }while(scan<PLC32(0));
                copy+=520;++wheel;
            }while(wheel<4);
            player+=19;
        }while(--remaining!=0);
    }
    model=0;racer_offset=0;camera_offset=0;player_offset=0;
    projection=(volatile uint32_t *)(void *)g_raceSetupProjection;
    shadow=(volatile uint32_t *)(void *)g_raceShadowGeometryScratch;
    if(g_NumRacers>0)do {
        placement=(volatile int32_t *)((uint8_t *)g_pActivePLC+(uint32_t)*(volatile int32_t *)g_pTrackRoadSequence*20u);
        ix=(int32_t)((uint32_t)placement[3]+25600u);
        iy=(int32_t)((g_NumRacers==1?40u:30u)-(uint32_t)placement[4]);
        iz=(int32_t)((uint32_t)placement[5]+25600u);
        world_x=(double)ix;world_y=(double)iy;world_z=(double)iz;
        road=(uint8_t *)g_pTrackRoadSequence;
        __asm {mov eax,road}
        __asm {fld qword ptr [eax+4]}
        __asm {fsub qword ptr [g_raceSetupHalfPi]}
        __asm {fstp qword ptr angle_argument}
        heading=Math_NormalizeAngleRadians(angle_argument);
        road=(uint8_t *)g_pTrackRoadSequence;
        __asm {mov eax,road}
        __asm {fld qword ptr [eax+4]}
        __asm {fsub qword ptr [g_raceSetupHalfPi]}
        __asm {fld st(0)}
        __asm {fcos}
        __asm {fstp tbyte ptr cosine}
        __asm {fsin}
        __asm {fstp tbyte ptr sine}
        if(g_NumRacers==1) {
            __asm {fld tbyte ptr cosine}
            __asm {fmul qword ptr [g_raceSetupGridDistance]}
            __asm {fadd qword ptr world_x}
            __asm {fstp qword ptr position_x}
            __asm {fld tbyte ptr sine}
            __asm {fmul qword ptr [g_raceSetupGridDistance]}
            __asm {fadd qword ptr world_z}
            __asm {fstp qword ptr position_z}
        }else {
            grid_row=g_raceFallbackOrder[model]/2;
            longitudinal=(int32_t)((uint32_t)grid_row*(uint32_t)-180-200u);
            lateral=((uint32_t)grid_row*2u==(uint32_t)g_raceFallbackOrder[model]?120:0)-60;
            __asm {fld tbyte ptr cosine}
            __asm {fimul dword ptr longitudinal}
            __asm {fld tbyte ptr sine}
            __asm {fimul dword ptr lateral}
            __asm {fsubp st(1),st(0)}
            __asm {fadd qword ptr world_x}
            __asm {fstp qword ptr position_x}
            __asm {fld tbyte ptr sine}
            __asm {fimul dword ptr longitudinal}
            __asm {fld tbyte ptr cosine}
            __asm {fimul dword ptr lateral}
            __asm {faddp st(1),st(0)}
            __asm {fadd qword ptr world_z}
            __asm {fstp qword ptr position_z}
        }
        R32(0x568)=0;
        RPOSITION(0,position_x);RPOSITION(8,world_y);RPOSITION(16,position_z);
        RPAIR(0x108,0,0);RPOSITION(0xf8,heading);RPAIR(0x100,0,0);RPAIR(0x110,0,0);
        /* The original indexes the local model extents by live racer here. */
        ix=rear_extent[model];iz=front_extent[model];
        __asm {fld qword ptr heading}
        __asm {fcos}
        __asm {fstp tbyte ptr cosine}
        __asm {fld qword ptr heading}
        __asm {fsin}
        __asm {fstp tbyte ptr sine}
        racer=g_pGameRacerStates+racer_offset;
        __asm {mov eax,racer}
        __asm {fld tbyte ptr cosine}
        __asm {fimul dword ptr ix}
        __asm {fsubr qword ptr [eax]}
        __asm {fstp qword ptr [eax+0x48]}
        racer=g_pGameRacerStates+racer_offset;
        __asm {mov eax,racer}
        __asm {fld tbyte ptr sine}
        __asm {fimul dword ptr ix}
        __asm {fsubr qword ptr [eax+16]}
        __asm {fstp qword ptr [eax+0x50]}
        racer=g_pGameRacerStates+racer_offset;
        __asm {mov eax,racer}
        __asm {fld tbyte ptr cosine}
        __asm {fimul dword ptr iz}
        __asm {fadd qword ptr [eax]}
        __asm {fstp qword ptr [eax+0x68]}
        racer=g_pGameRacerStates+racer_offset;
        __asm {mov eax,racer}
        __asm {fld tbyte ptr sine}
        __asm {fimul dword ptr iz}
        __asm {fadd qword ptr [eax+16]}
        __asm {fstp qword ptr [eax+0x70]}
        RPAIR(0x58,0,0);
        RPAIR(0x60,0,0);
        RPAIR(0x78,0,0);
        RPAIR(0x80,0,0);
        RPAIR(0xa8,0,0x40240000);
        RPAIR(0xc8,0x70a3d70a,0x3fef0a3d);
        RPAIR(0xd0,0x70a3d70a,0x3fef0a3d);
        RPAIR(0xd8,0,0x40418000);
        RPAIR(0xe0,0,0x40340000);
        RPAIR(0xe8,0,0x40490000);
        RPAIR(0xf0,0,0x40540000);
        R32(0x150)=0;
        R32(0x154)=0;
        R32(0x158)=0;
        R32(0x15c)=0;
        RPOSITION(0x120,world_y);
        RPOSITION(0x128,world_y);
        RPAIR(0x148,0x9999999a,0x3fd99999);
        R32(0x270)=0;
        RPAIR(0x130,0x47ae147b,0x3f847ae1);
        R32(0x344)=0;
        R32(0x348)=0;
        R32(0x34c)=0;
        R32(0x27c)=1;
        RPAIR(0x290,0,0);
        RD(0x280)=(double)(int32_t)(R32(0x27c)*5u-5u);
        R32(0x350)=0;
        R32(0x364)=R32(0x568);
        R32(0x368)=R32(0x364);
        R32(0x36c)=0;
        R32(0x370)=0;
        R32(0x3dc)=0;
        R32(0x404)=0;
        R32(0x42c)=0;
        R32(0x454)=0;
        R32(0x47c)=0;
        R32(0x4a4)=0;
        R32(0x4cc)=0;
        R32(0x4f4)=0;
        R32(0x634)=0x41200000;
        R32(0x638)=0x457a0000;
        R32(0x51c)=0;
        R32(0x520)=0;
        R32(0x528)=0;
        R32(0x39c)=g_raceFallbackOrder[model];
        R32(0x3a0)=0;
        RPAIR(0x534,0,0x40590000);
        R32(0x53c)=0;
        R32(0x540)=0;
        R32(0x544)=0;
        R32(0x548)=0;
        R32(0x54c)=0;
        R32(0x554)=0;
        R32(0x558)=0;
        R32(0x564)=0;
        racer=g_pGameRacerStates+racer_offset;
        divisor=(int32_t)(R32(0x568)+4u);
        __asm {fild dword ptr [g_TrackSplineCount]}
        __asm {fild dword ptr divisor}
        __asm {fdivrp st(1),st(0)}
        __asm {fmul qword ptr [g_raceSetupSectionScale]}
        converted=(int32_t)_ftol();
        *(volatile int32_t *)(racer+0x378)=converted;
        R32(0x340)=0;
        RPAIR(0x4834,0,0);
        RPAIR(0x483c,0,0);
        R32(0x580)=0;
        RD(0x584)=(RD(0x108)*g_raceSetupDegrees+RD(0xb8))*g_raceSetupAngleScale;
        RD(0x58c)=(RD(0x110)*g_raceSetupDegrees+RD(0xc0))*g_raceSetupAngleScale;
        RPAIR(0x594,0,0x3ff00000);
        RPAIR(0x59c,0,0);
        R32(0x5b0)=rear_extent[PLAYER32(player_offset)];
        R32(0x5ac)=front_extent[PLAYER32(player_offset)];
        R32(0x5c4)=0;
        R32(0x604)=0;
        R32(0x550)=0;
        RPAIR(0x60c,0,0);
        RPAIR(0x614,0,0);
        RPAIR(0x61c,0,0);
        RPAIR(0x624,0,0);
        RPAIR(0x62c,0,0);
        CD(0)=(double)g_raceSetupModelMass[PLAYER32(player_offset)];
        CPAIR(8,0,0x40bf4000u);CPAIR(0x10,0x33333333u,0x3fe33333u);
        ix=g_ghostWheelOffsetX5533B0[PLAYER32(player_offset)][0];
        __asm {fild dword ptr ix}
        __asm {fmul qword ptr [g_raceSetupWorldScale]}
        __asm {fabs}
        __asm {fmul qword ptr [g_raceSetupFrontScale]}
        racer=g_pVehicleCameraStates+camera_offset;
        __asm {mov eax,racer}
        __asm {fstp qword ptr [eax+0x18]}
        ix=g_ghostWheelOffsetX5533B0[PLAYER32(player_offset)][2];
        __asm {fild dword ptr ix}
        __asm {fmul qword ptr [g_raceSetupWorldScale]}
        __asm {fabs}
        __asm {fmul qword ptr [g_raceSetupRearScale]}
        racer=g_pVehicleCameraStates+camera_offset;
        __asm {mov eax,racer}
        __asm {fstp qword ptr [eax+0x20]}
        pair.word[1]=R32(0xfc);pair.word[0]=R32(0xf8);
        words=(volatile uint32_t *)(g_pVehicleCameraStates+camera_offset+0x28);
        words[1]=pair.word[1];words[0]=pair.word[0];CPAIR(0x30,0,0);
        j=0;
        do {CD(0x38+j*8)=RD(0)*g_raceSetupWorldScale;CD(0x50+j*8)=RD(16)*g_raceSetupWorldScale;}while(++j<3);
        CD(0x68)=RD(0)*g_raceSetupWorldScale;CD(0x70)=RD(16)*g_raceSetupWorldScale;
        CPAIR(0x78,0,0);CPAIR(0x80,0,0);CPAIR(0x88,0,0);CPAIR(0x90,0,0);CPAIR(0x98,0,0);
        CPAIR(0xb4,0,0);CPAIR(0xbc,0,0);CPAIR(0xc4,0xcccccccdu,0x4010ccccu);CPAIR(0xcc,0xcccccccdu,0x4010ccccu);
        *(volatile uint32_t *)(g_pVehicleCameraStates+camera_offset+0xd4)=0;
        CPAIR(0xac,0,0);CPAIR(0xd8,0,0);
        if(PLAYER32(player_offset)==7) {
            projection[0]=4;projection[1]=4;
            projection[2]=15;projection[3]=(uint32_t)-10;projection[4]=10;
            projection[5]=15;projection[6]=(uint32_t)-25;projection[7]=10;
            projection[8]=15;projection[9]=(uint32_t)-40;projection[10]=10;
            projection[11]=15;projection[12]=(uint32_t)-55;projection[13]=10;
            projection[14]=11;projection[15]=0;projection[16]=1;projection[17]=244;
            projection[18]=11;projection[19]=1;projection[20]=2;projection[21]=244;
            projection[22]=11;projection[23]=2;projection[24]=3;projection[25]=244;
            projection[26]=7;ix=g_raceProjectionWidth552D80;
            projection[27]=3;projection[28]=0;projection[29]=0x7500;projection[30]=0x1f00;
            projection[31]=0x9400;projection[32]=0;iz=g_raceProjectionHeight552F5C;
            projection[33]=(uint32_t)ix*50u;projection[34]=(uint32_t)iz*50u;
        }
        if(racer_offset==0) {
            racer=g_pGameRacerStates;
            __asm {mov eax,racer}
            __asm {fld qword ptr [eax]}
            g_raceFirstPositionX5530BC=(int32_t)_ftol();
            racer=g_pGameRacerStates;
            __asm {mov eax,racer}
            __asm {fld qword ptr [eax+8]}
            g_raceFirstPositionY5530C0=(int32_t)_ftol();
            racer=g_pGameRacerStates;
            __asm {mov eax,racer}
            __asm {fld qword ptr [eax+16]}
            g_raceFirstPositionZ5530C4=(int32_t)_ftol();
        }
        min_x=1000;max_x=-1000;min_z=1000;max_z=-1000;
        mesh=(volatile int32_t *)(void *)g_ghostCarModels5DB000[PLAYER32(player_offset)];
        remaining=mesh[0];vertex=mesh+2;
        if(remaining>0)do {
            ix=vertex[0];iz=vertex[2];
            if(max_x<ix)max_x=ix;if(max_z<iz)max_z=iz;
            if(ix<min_x)min_x=ix;if(iz<min_z)min_z=iz;
            vertex+=3;
        }while(--remaining!=0);
        bound_min_x=g_raceSetupBoundsScale*(double)min_x;RD(0x2fc)=bound_min_x;
        bound_min_z=g_raceSetupBoundsScale*(double)min_z;RD(0x31c)=bound_min_z;
        RD(0x304)=bound_min_x;
        bound_max_z=g_raceSetupBoundsScale*(double)max_z;bound_max_x=g_raceSetupBoundsScale*(double)max_x;
        RD(0x324)=bound_max_z;RPOSITION(0x30c,bound_max_x);RD(0x32c)=bound_max_z;
        RPOSITION(0x314,bound_max_x);RD(0x334)=bound_min_z;
        bound_min_x=(double)min_x*g_raceSetupCameraBoundsScale;CD(0xf0)=bound_min_x;
        bound_min_z=(double)min_z*g_raceSetupCameraBoundsScale;CD(0x110)=bound_min_z;
        bound_max_z=(double)max_z*g_raceSetupCameraBoundsScale;bound_max_x=(double)max_x*g_raceSetupCameraBoundsScale;
        CD(0xf8)=bound_min_x;CD(0x118)=bound_max_z;CD(0x100)=bound_max_x;CD(0x120)=bound_max_z;
        CD(0x108)=bound_max_x;CD(0x128)=bound_min_z;CPAIR(0x130,0,0x40100000u);
        R32(0x5b4)=(uint32_t)max_x;R32(0x5b8)=(uint32_t)min_x;R32(0x5bc)=(uint32_t)max_z;R32(0x5c0)=(uint32_t)min_z;
        shadow[0]=4;shadow[1]=2;shadow[2]=max_x;shadow[3]=0;shadow[4]=max_z;
        shadow[5]=min_x;shadow[6]=0;shadow[7]=max_z;shadow[8]=max_x;shadow[9]=0;shadow[10]=min_z;
        shadow[11]=min_x;shadow[12]=0;shadow[13]=min_z;
        shadow[14]=20;shadow[15]=0;shadow[16]=1;shadow[17]=3;shadow[18]=40;shadow[19]=20;
        shadow[20]=0;shadow[21]=3;shadow[22]=2;shadow[23]=40;shadow[24]=0;
        projection+=50;camera_offset+=0x1d0;player_offset+=76;racer_offset+=0x484c;shadow+=30;++model;
    }while(model<g_NumRacers);
}
#undef PLC32
#undef PLAYER32
#undef R32
#undef RD
#undef CD
#undef RPAIR
#undef RPOSITION
#undef CPAIR
#undef ABS32
