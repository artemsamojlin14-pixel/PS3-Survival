#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <io/pad.h>
#include <tiny3d.h>

#define WORLD_LIMIT 52.0f
#define PI 3.14159265358979323846f
#define TERRAIN_STEP 3.5f
#define TERRAIN_CELLS 32

static unsigned int hash_xy(int x, int z);
static float terrain_height(float x, float z);
static void vertex(float x, float y, float z, u32 color);

static float player_x = 0.0f;
static float player_z = 8.0f;
static float yaw = 0.0f;
static float pitch = 0.0f;
static float walk_phase = 0.0f;

#define RESOURCE_COUNT 12
typedef struct { float x, z; int kind, taken; } Resource;
static Resource resources[RESOURCE_COUNT * 2];
static int sticks = 0, stones = 0, campfire_built = 0;
static int cross_was_down = 0, triangle_was_down = 0;

static void init_resources(void)
{
    int i;
    for (i=0;i<RESOURCE_COUNT*2;i++) {
        unsigned int h=hash_xy(i*23+211,i*47-91);
        resources[i].x=(float)((int)(h%89u)-44);
        resources[i].z=(float)((int)((h>>8)%89u)-44);
        resources[i].kind=(i<RESOURCE_COUNT)?0:1;
        resources[i].taken=0;
    }
}

static void draw_resources(void)
{
    int i;
    tiny3d_SetPolygon(TINY3D_QUADS);
    for (i=0;i<RESOURCE_COUNT*2;i++) {
        Resource *r=&resources[i];
        float y=terrain_height(r->x,r->z)+0.08f;
        float dx=r->x-player_x, dz=r->z-player_z;
        if (r->taken || dx*dx+dz*dz<2.2f) continue;
        if (r->kind==0) {
            vertex(r->x-0.42f,y,r->z-0.10f,0xff65462d);
            vertex(r->x+0.42f,y,r->z-0.10f,0xff65462d);
            vertex(r->x+0.42f,y+0.13f,r->z+0.10f,0xff91643c);
            vertex(r->x-0.42f,y+0.13f,r->z+0.10f,0xff91643c);
        } else {
            vertex(r->x-0.20f,y,r->z-0.20f,0xff65675f);
            vertex(r->x+0.20f,y,r->z-0.20f,0xff65675f);
            vertex(r->x+0.20f,y+0.28f,r->z+0.20f,0xff929087);
            vertex(r->x-0.20f,y+0.28f,r->z+0.20f,0xff929087);
        }
    }
    tiny3d_End();
}

static void draw_campfire(void)
{
    float x=player_x+4.0f, z=player_z+2.0f;
    float y=terrain_height(x,z)+0.05f;
    if (!campfire_built) return;
    tiny3d_SetPolygon(TINY3D_QUADS);
    vertex(x-0.65f,y,z-0.12f,0xff493326); vertex(x+0.65f,y,z-0.12f,0xff493326);
    vertex(x+0.65f,y+0.16f,z+0.12f,0xff69472c); vertex(x-0.65f,y+0.16f,z+0.12f,0xff69472c);
    vertex(x-0.12f,y,z-0.65f,0xff493326); vertex(x+0.12f,y,z-0.65f,0xff493326);
    vertex(x+0.12f,y+0.16f,z+0.65f,0xff69472c); vertex(x-0.12f,y+0.16f,z+0.65f,0xff69472c);
    tiny3d_End();
    tiny3d_SetPolygon(TINY3D_TRIANGLES);
    vertex(x-0.38f,y+0.15f,z,0xffff6a16); vertex(x+0.38f,y+0.15f,z,0xffff6a16); vertex(x,y+1.25f,z,0xffffd04a);
    vertex(x,y+0.15f,z-0.30f,0xffd52d0d); vertex(x,y+0.15f,z+0.30f,0xffd52d0d); vertex(x,y+0.95f,z,0xffffa52b);
    tiny3d_End();
}

static void interact(const padData *pad)
{
    int i, best=-1;
    float best_d=2.8f*2.8f;
    int cross_down=(pad->BTN_CROSS!=0);
    int triangle_down=(pad->BTN_TRIANGLE!=0);
    if (cross_down && !cross_was_down) {
        for (i=0;i<RESOURCE_COUNT*2;i++) {
            float dx=resources[i].x-player_x, dz=resources[i].z-player_z;
            float d=dx*dx+dz*dz;
            if (!resources[i].taken && d<best_d) { best=i; best_d=d; }
        }
        if (best>=0) {
            resources[best].taken=1;
            if (resources[best].kind==0) sticks++; else stones++;
        }
    }
    if (triangle_down && !triangle_was_down && !campfire_built && sticks>=3 && stones>=2) {
        sticks-=3; stones-=2; campfire_built=1;
    }
    cross_was_down=cross_down;
    triangle_was_down=triangle_down;
}


static float clampf(float v, float lo, float hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static unsigned int hash_xy(int x, int z)
{
    unsigned int n = (unsigned int)x * 374761393u + (unsigned int)z * 668265263u;
    n = (n ^ (n >> 13)) * 1274126177u;
    return n ^ (n >> 16);
}

static float terrain_height(float x, float z)
{
    return 0.20f * sinf(x * 0.075f) * cosf(z * 0.061f)
         + 0.12f * sinf((x + z) * 0.11f)
         + 0.07f * cosf((x - z) * 0.17f);
}

static void vertex(float x, float y, float z, u32 color)
{
    tiny3d_VertexPos(x, y, z);
    tiny3d_VertexColor(color);
}

static void draw_ground(void)
{
    int gx, gz;
    tiny3d_SetPolygon(TINY3D_QUADS);
    for (gx = -TERRAIN_CELLS/2; gx < TERRAIN_CELLS/2; ++gx) {
        for (gz = -TERRAIN_CELLS/2; gz < TERRAIN_CELLS/2; ++gz) {
            float x0 = (float)gx * TERRAIN_STEP;
            float z0 = (float)gz * TERRAIN_STEP;
            float x1 = x0 + TERRAIN_STEP;
            float z1 = z0 + TERRAIN_STEP;
            unsigned int h = hash_xy(gx, gz);
            u32 c = 0xff000000u | ((h & 15u) + 35u) << 16
                  | (((h >> 4) & 15u) + 57u) << 8
                  | (((h >> 8) & 15u) + 31u);
            vertex(x0, terrain_height(x0,z0), z0, c);
            vertex(x1, terrain_height(x1,z0), z0, c);
            vertex(x1, terrain_height(x1,z1), z1, c);
            vertex(x0, terrain_height(x0,z1), z1, c);
        }
    }
    tiny3d_End();
}

static void draw_tree_trunks(void)
{
    int gx, gz;
    tiny3d_SetPolygon(TINY3D_QUADS);
    for (gx=-8; gx<=8; ++gx) {
        for (gz=-8; gz<=8; ++gz) {
            unsigned int h=hash_xy(gx+31,gz-17);
            float x=(float)gx*6.2f + (float)(h&255u)/255.0f*2.8f;
            float z=(float)gz*6.2f + (float)((h>>8)&255u)/255.0f*2.8f;
            float dx=x-player_x, dz=z-player_z;
            float w=0.25f+(float)((h>>16)&31u)/150.0f;
            float base=terrain_height(x,z);
            float top=base+3.4f+(float)((h>>21)&31u)/35.0f;
            u32 bark=(h&1u)?0xff493426:0xff59402c;
            if ((h%4u)==0u || dx*dx+dz*dz<10.0f) continue;
            vertex(x-w,base,z+w,bark); vertex(x+w,base,z+w,bark);
            vertex(x+w,top,z+w,bark); vertex(x-w,top,z+w,bark);
            vertex(x+w,base,z-w,bark); vertex(x-w,base,z-w,bark);
            vertex(x-w,top,z-w,bark); vertex(x+w,top,z-w,bark);
            vertex(x-w,base,z-w,bark); vertex(x-w,base,z+w,bark);
            vertex(x-w,top,z+w,bark); vertex(x-w,top,z-w,bark);
            vertex(x+w,base,z+w,bark); vertex(x+w,base,z-w,bark);
            vertex(x+w,top,z-w,bark); vertex(x+w,top,z+w,bark);
        }
    }
    tiny3d_End();
}

static void draw_tree_canopies(void)
{
    int gx, gz, layer;
    const u32 greens[3]={0xff24452b,0xff2e5732,0xff3a6539};
    tiny3d_SetPolygon(TINY3D_TRIANGLES);
    for (gx=-8; gx<=8; ++gx) {
        for (gz=-8; gz<=8; ++gz) {
            unsigned int h=hash_xy(gx+31,gz-17);
            float x=(float)gx*6.2f + (float)(h&255u)/255.0f*2.8f;
            float z=(float)gz*6.2f + (float)((h>>8)&255u)/255.0f*2.8f;
            float dx=x-player_x, dz=z-player_z;
            float base=terrain_height(x,z)+2.0f;
            if ((h%4u)==0u || dx*dx+dz*dz<10.0f) continue;
            for (layer=0;layer<3;layer++) {
                float y=base+(float)layer*1.05f;
                float r=1.55f-(float)layer*0.28f+(float)((h>>18)&7u)*0.025f;
                float tip=y+2.6f-(float)layer*0.18f;
                u32 col=greens[(layer+(int)(h%3u))%3];
                vertex(x-r,y,z-r,col); vertex(x+r,y,z-r,col); vertex(x,y+0.3f,z+r,col);
                vertex(x+r,y,z-r,col); vertex(x+r,y,z+r,col); vertex(x,y+0.3f,z-r,col);
                vertex(x+r,y,z+r,col); vertex(x-r,y,z+r,col); vertex(x,y+0.3f,z-r,col);
                vertex(x-r,y,z+r,col); vertex(x-r,y,z-r,col); vertex(x,y+0.3f,z-r,col);
                vertex(x-r,y,z-r,col); vertex(x+r,y,z-r,col); vertex(x,tip,z,col);
                vertex(x+r,y,z-r,col); vertex(x+r,y,z+r,col); vertex(x,tip,z,col);
                vertex(x+r,y,z+r,col); vertex(x-r,y,z+r,col); vertex(x,tip,z,col);
                vertex(x-r,y,z+r,col); vertex(x-r,y,z-r,col); vertex(x,tip,z,col);
            }
        }
    }
    tiny3d_End();
}

static void draw_rocks_and_logs(void)
{
    int i;
    tiny3d_SetPolygon(TINY3D_QUADS);
    for (i=0;i<76;i++) {
        unsigned int h=hash_xy(i*13+7,i*29-3);
        float x=(float)((int)(h%105u)-52);
        float z=(float)((int)((h>>8)%105u)-52);
        float dx=x-player_x, dz=z-player_z;
        float w=0.35f+(float)((h>>16)&15u)*0.055f;
        float y=terrain_height(x,z);
        u32 col=(h&1u)?0xff565a54:0xff68665b;
        if (dx*dx+dz*dz<7.0f) continue;
        vertex(x-w,y,z+w,col); vertex(x+w,y,z+w,col); vertex(x+w,y+w,z+w,col); vertex(x-w,y+w,z+w,col);
        vertex(x+w,y,z-w,col); vertex(x-w,y,z-w,col); vertex(x-w,y+w,z-w,col); vertex(x+w,y+w,z-w,col);
        vertex(x-w,y,z-w,col); vertex(x-w,y,z+w,col); vertex(x-w,y+w,z+w,col); vertex(x-w,y+w,z-w,col);
        vertex(x+w,y,z+w,col); vertex(x+w,y,z-w,col); vertex(x+w,y+w,z-w,col); vertex(x+w,y+w,z+w,col);
        vertex(x-w,y+w,z+w,col); vertex(x+w,y+w,z+w,col); vertex(x+w,y+w,z-w,col); vertex(x-w,y+w,z-w,col);
    }
    tiny3d_End();

    /* Fallen timber: long, low world-space logs. */
    tiny3d_SetPolygon(TINY3D_QUADS);
    for (i=0;i<18;i++) {
        unsigned int h=hash_xy(i*41+5,i*19+9);
        float x=(float)((int)(h%91u)-45);
        float z=(float)((int)((h>>8)%91u)-45);
        float y=terrain_height(x,z)+0.22f;
        float len=1.5f+(float)(h%12u)*0.12f;
        if ((x-player_x)*(x-player_x)+(z-player_z)*(z-player_z)<12.0f) continue;
        vertex(x-len,y,z-0.18f,0xff493326); vertex(x+len,y,z-0.18f,0xff493326);
        vertex(x+len,y+0.36f,z-0.18f,0xff493326); vertex(x-len,y+0.36f,z-0.18f,0xff493326);
        vertex(x+len,y,z+0.18f,0xff60442d); vertex(x-len,y,z+0.18f,0xff60442d);
        vertex(x-len,y+0.36f,z+0.18f,0xff60442d); vertex(x+len,y+0.36f,z+0.18f,0xff60442d);
        vertex(x-len,y,z-0.18f,0xff513a29); vertex(x-len,y,z+0.18f,0xff513a29);
        vertex(x-len,y+0.36f,z+0.18f,0xff513a29); vertex(x-len,y+0.36f,z-0.18f,0xff513a29);
        vertex(x+len,y,z+0.18f,0xff513a29); vertex(x+len,y,z-0.18f,0xff513a29);
        vertex(x+len,y+0.36f,z-0.18f,0xff513a29); vertex(x+len,y+0.36f,z+0.18f,0xff513a29);
    }
    tiny3d_End();
}

static void draw_underbrush(void)
{
    int i;
    tiny3d_SetPolygon(TINY3D_TRIANGLES);
    for (i=0;i<180;i++) {
        unsigned int h=hash_xy(i*17+101,i*37-53);
        float x=(float)((int)(h%105u)-52);
        float z=(float)((int)((h>>8)%105u)-52);
        float y=terrain_height(x,z);
        float r=0.22f+(float)(h%9u)*0.045f;
        float ht=0.25f+(float)((h>>12)&7u)*0.07f;
        u32 c=(h&1u)?0xff31502c:0xff405d32;
        if ((x-player_x)*(x-player_x)+(z-player_z)*(z-player_z)<5.0f) continue;
        vertex(x-r,y,z,c); vertex(x+r,y,z,c); vertex(x,y+ht,z+r,c);
        vertex(x,y,z-r,c); vertex(x+r,y,z,c); vertex(x,y+ht,z+r,c);
    }
    tiny3d_End();
}

static void update_player(const padData *pad)
{
    float lx=((float)pad->ANA_L_H-128.0f)/127.0f;
    float ly=((float)pad->ANA_L_V-128.0f)/127.0f;
    float rx=((float)pad->ANA_R_H-128.0f)/127.0f;
    float ry=((float)pad->ANA_R_V-128.0f)/127.0f;
    float forward, strafe, magnitude, speed=0.045f;
    const float dead=0.16f;

    if (fabsf(lx)<dead) lx=0.0f;
    if (fabsf(ly)<dead) ly=0.0f;
    if (fabsf(rx)<dead) rx=0.0f;
    if (fabsf(ry)<dead) ry=0.0f;

    yaw += rx*0.035f;
    if (yaw > PI) yaw -= 2.0f*PI;
    if (yaw < -PI) yaw += 2.0f*PI;
    pitch = clampf(pitch-ry*0.018f,-0.72f,0.72f);
    forward = -ly;
    strafe = lx;
    magnitude=sqrtf(forward*forward+strafe*strafe);
    if (magnitude>1.0f) { forward/=magnitude; strafe/=magnitude; }
    player_x += (sinf(yaw)*forward + cosf(yaw)*strafe)*speed;
    player_z += (-cosf(yaw)*forward + sinf(yaw)*strafe)*speed;
    player_x=clampf(player_x,-WORLD_LIMIT,WORLD_LIMIT);
    player_z=clampf(player_z,-WORLD_LIMIT,WORLD_LIMIT);
    if (magnitude>0.1f) walk_phase += magnitude*0.18f;
}

int main(int argc, const char *argv[])
{
    padInfo padinfo;
    padData pad;
    MATRIX projection, view;
    VECTOR eye, target, up;
    int i;

    (void)argc; (void)argv;
    ioPadInit(7);
    init_resources();
    if (tiny3d_Init(TINY3D_Z16 | 4*1024*1024) != TINY3D_OK) return 1;

    tiny3d_SetLightsOff();
    tiny3d_SetAmbientLight(0.75f,0.75f,0.75f);

    for (;;) {
        ioPadGetInfo(&padinfo);
        memset(&pad,0,sizeof(pad));
        /* Center analog sticks when no controller is connected. */
        pad.ANA_L_H=128; pad.ANA_L_V=128;
        pad.ANA_R_H=128; pad.ANA_R_V=128;
        for (i=0;i<MAX_PADS;i++) {
            if (padinfo.status[i]) {
                ioPadGetData(i,&pad);
                break;
            }
        }
        if (pad.BTN_START) break;
        update_player(&pad);
        interact(&pad);

        eye.x=player_x;
        eye.y=terrain_height(player_x,player_z)+1.68f+((abs((int)pad.ANA_L_H-128)>20 || abs((int)pad.ANA_L_V-128)>20)?sinf(walk_phase)*0.025f:0.0f);
        eye.z=player_z;
        target.x=player_x+sinf(yaw)*cosf(pitch);
        target.y=eye.y+sinf(pitch);
        target.z=player_z-cosf(yaw)*cosf(pitch);
        up.x=0.0f; up.y=1.0f; up.z=0.0f;
        view=MakeLookAtMatrix(eye,target,up);
        projection=MatrixProjPerspective(68.0f,16.0f/9.0f,0.12f,190.0f);

        tiny3d_Clear(0xff87979b,TINY3D_CLEAR_ALL);
        tiny3d_Project3D();
        tiny3d_SetProjectionMatrix(&projection);
        tiny3d_SetMatrixModelView(&view);

        draw_ground();
        draw_rocks_and_logs();
        draw_tree_trunks();
        draw_tree_canopies();
        draw_underbrush();
        draw_resources();
        draw_campfire();

        tiny3d_Flip();
    }
    tiny3d_Exit();
    return 0;
}
