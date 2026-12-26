/* The Super T-Bass window: how the bars, the laser, the liquid metal, sparks and drops move. Units: points of the plate's picture; y counts up from the floor. 120 steps a second. */
#include <math.h>
#include <string.h>
#define BARS 10
#define CELLS 304                            /* the liquid, one cell a unit, from x = 38 */

#define HALF 10.04f
#define STEP (1.56f/BARS)                    /* the laser needs this long from bar to bar */
#define DT (1/120.f)
typedef struct { float x, y, z, vx, vy, vz, r, life, age; } Dot;
typedef struct {
    double t; float tall, every, since;            /* time; the laser comes every `every` seconds; time since it came, < 0: not yet */
    float want[BARS], h[BARS], held[BARS], body[BARS], melt[BARS], hot[BARS], wide[BARS], peak[BARS], fall[BARS], cut[BARS];
    float lvl[CELLS], eta[CELLS], vel[CELLS], heat[CELLS]; Dot spark[1400], drop[140]; int ns, nd; float beam, bx, by, flash; unsigned seed; int last;
} Sim;
static inline float cl(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float sst(float a, float b, float v) { float t = cl((v-a)/(b-a), 0, 1); return t*t*(3-2*t); }
static inline float bar_x(int i) { return 190+(i-(BARS-1)*.5f)*29.354f; }
static float rnd(Sim *s) { s->seed = s->seed*1664525u+1013904223u; return (s->seed >> 8)/16777216.f; }
static void sim_start(Sim *s, float first, float tall) { memset(s, 0, sizeof *s); s->tall = tall; s->every = 45; s->since = -first; s->seed = 7; s->last = -1; }
static void sim_step(Sim *s) {
    const float dt = DT; s->t += dt; s->since += dt; if (s->since >= s->every) s->since -= s->every; float q = s->since, in[CELLS] = {0}; int target = -1;
    float up1 = 1-expf(-dt*38), dn1 = 1-expf(-dt*7), cool = expf(-3.2f*dt);
    for (int i = 0; i < BARS; i++) {
        float hit = .34f+(BARS-1-i)*STEP, up = 3.3f+i*(1.f/BARS), w = s->want[i]*s->tall, m = q-hit; if (w < 1.6f) w = 1.6f;
        if (q < hit || q > up+1.5f) s->h[i] += (w-s->h[i])*(w > s->h[i] ? up1 : dn1);
        if (q < hit || q > up+1.5f) { s->held[i] = s->body[i] = s->h[i]; s->melt[i] = 0; s->wide[i] = 1; s->hot[i] *= cool; if (s->h[i] > s->peak[i]) s->peak[i] = s->h[i], s->fall[i] = -6; else { s->fall[i] += 60*dt; if (s->fall[i] > 0) s->peak[i] -= s->fall[i]*dt; } }
        else {
            float old = s->body[i], f = cl((m-.10f)/.74f, 0, 1), sl = 1-powf(1-f, 2.2f); sl = 1-sl*sl*(3-2*sl);
            if (q < up) { s->body[i] = s->held[i]*sl; s->melt[i] = sst(0, .30f, m); s->wide[i] = 1+.7f*sst(.1f, .7f, m); s->hot[i] = m < .16f ? sst(0, .12f, m) : fmaxf(0, s->hot[i]-dt*.62f); s->peak[i] = s->body[i]; }
            else { float r = cl((q-up)/1.15f, 0, 1), e = 1-powf(1-r, 3)*cosf(r*4.6f); if (q-up < dt*1.5f) s->hot[i] = s->heat[(int)cl(bar_x(i)-38, 0, CELLS-1)], s->cut[i] = 0;      /* a new bar, pulled out of the liquid and still warm from it */ { float to = .46f*s->tall, k = sst(.15f, .8f, r); if (q-up < dt*1.5f) s->h[i] = to; to += (w-to)*k; s->h[i] += (to-s->h[i])*(to > s->h[i] ? up1 : dn1); } s->body[i] = s->h[i]*e;      /* it moves with the music while it still rises */ s->melt[i] = 1-sst(.70f, 1.45f, q-up); s->wide[i] = 1.6f-.6f*sst(0, .8f, r); s->hot[i] *= expf(-1.6f*dt); s->peak[i] = s->held[i] = s->body[i]; }
            float dv = (old-s->body[i])*2*HALF; if (dv > 0 && q < up) for (int x = 0; x < CELLS; x++) { float d = (x+38-bar_x(i))/9; if (d*d < 9) in[x] += dv*expf(-d*d)/(9*1.7725f); }
            if (m >= 0 && m < dt) { target = i; s->cut[i] = fmaxf(s->held[i]*.70f, 4); for (int k = 0; k < 4 && s->nd < 139 && s->peak[i] > s->held[i]+1; k++) s->drop[s->nd++] = (Dot){bar_x(i)-7.2f+4.8f*k, s->peak[i], 0, (rnd(s)-.5f)*22, 5+18*rnd(s), (rnd(s)-.4f)*18, 1.3f+.5f*rnd(s), 3, 0};      /* its cap melts with it */
                for (int k = 0; k < 14 && s->nd < 139; k++) s->drop[s->nd++] = (Dot){bar_x(i)+(rnd(s)-.5f)*16, s->held[i]*(.5f+.5f*rnd(s)), (rnd(s)-.3f)*8, (rnd(s)-.6f)*75, 25+75*rnd(s), (rnd(s)-.45f)*36, .5f+1.3f*rnd(s)*rnd(s), 1.8f, 0}; }
        }
    }
    float gone = q > 3.6f ? sst(3.6f, 5.4f, q) : 0, flat = q > 1.7f && q < 6 ? sst(1.7f, 2.6f, q) : 0, level = 0, film = q > 0 ? sst(2.0f, 2.9f, q)*(1-sst(4.6f, 5.4f, q)) : 0;
    for (int x = 0; x < CELLS; x++) s->lvl[x] += in[x]*.80f, level += s->lvl[x]/CELLS;      /* everything runs out flat: to one level, and that sinks to a shallow lake */
    if (flat > 0) for (int x = 0; x < CELLS; x++) s->lvl[x] += (level-s->lvl[x])*8.f*flat*dt-(s->lvl[x] > 9 ? (s->lvl[x]-9)*2.6f*flat*dt : 0);
    for (int k = 0; k < 10; k++) { float o[CELLS], p[CELLS]; memcpy(o, s->lvl, sizeof o); memcpy(p, s->heat, sizeof p); for (int x = 0; x < CELLS; x++) { int a = x ? x-1 : 0, b = x < CELLS-1 ? x+1 : x; s->lvl[x] = o[x]+.42f*(o[a]+o[b]-2*o[x]); s->heat[x] = p[x]+.05f*(p[a]+p[b]-2*p[x]); } }
    for (int x = 0; x < CELLS; x++) { s->heat[x] = fmaxf(s->heat[x], cl(in[x]*8.8f, 0, 1)); s->heat[x] = fmaxf(0, s->heat[x]-dt*.62f*(.35f+s->heat[x])); s->lvl[x] *= expf(-3.4f*gone*dt); if (q < .3f || q > 6.f) s->lvl[x] *= .9f, s->heat[x] *= .9f; }
    for (int k = 0; k < 2; k++) { float o[CELLS], d = dt/2; memcpy(o, s->eta, sizeof o); for (int x = 0; x < CELLS; x++) { int a = x ? x-1 : 0, b = x < CELLS-1 ? x+1 : x; float goal = s->lvl[x];      /* the liquid does not follow the music (user) */
        s->vel[x] += d*(-150*(o[x]-goal)+1500*(o[a]+o[b]-2*o[x])-9.f*s->vel[x]); s->eta[x] = o[x]+d*s->vel[x]; float least = 2.f*film; if (s->eta[x] < least) { s->eta[x] = least; if (s->vel[x] < 0) s->vel[x] = 0; } } }
    s->beam = 0; s->flash *= expf(-10.7f*dt);
    if (q >= 0 && q < 2.05f) {
        float p = (q-.34f)/STEP; int i = BARS-1-(int)cl(floorf(p), 0, BARS-1); float f = p < 0 ? 0 : p >= BARS ? 1 : p-floorf(p); s->bx = bar_x(i)+HALF*(1-2*f); int c = cl(s->bx-38, 0, CELLS-1); float y = fmaxf(s->held[i]*.70f, 4); if (q < dt*1.5f) s->by = y; s->by += (y-s->by)*(1-expf(-13*dt)); s->by = fmaxf(s->by, s->eta[c]+4);
        s->beam = q < .30f ? .10f+.10f*(rnd(s) > .4f) : q < 1.92f ? 1 : 1-sst(1.92f, 2.05f, q); if (target >= 0) s->flash = 1;
        if (q >= .30f && q < 1.94f) for (int k = 0; k < 8 && s->ns < 1390; k++) { float a = 1.35f+(rnd(s)+rnd(s)-1)*2.2f, v = 40+290*rnd(s)*rnd(s); s->spark[s->ns++] = (Dot){s->bx+1, s->by, 3, cosf(a)*v+20, sinf(a)*v, (rnd(s)-.3f)*v*.9f, .16f+.34f*rnd(s)*rnd(s), .20f+.75f*rnd(s)*rnd(s), 0}; }
    }
    if (q > 2.05f && q < 4) for (int k = 0; k < 3 && s->ns < 1380; k++) { int x = 2+(CELLS-4)*rnd(s); if (s->heat[x] > .5f && rnd(s) < .35f) s->spark[s->ns++] = (Dot){x+38, s->eta[x], 4*rnd(s), (rnd(s)-.5f)*50, 40+70*rnd(s), 30*rnd(s), .16f+.12f*rnd(s), .55f, 0}; }
    for (int k = 0; k < s->ns; k++) { Dot *p = s->spark+k; p->age += dt; p->x += p->vx*dt; p->y += p->vy*dt; p->z += p->vz*dt; p->vy -= 260*dt; p->vx *= .996f; if (p->y < .3f && p->vy < 0) p->vy *= -.38f, p->y = .3f; if (p->age > p->life) { *p = s->spark[--s->ns]; k--; } }
    for (int k = 0; k < s->nd; k++) { Dot *p = s->drop+k; p->age += dt; p->x += p->vx*dt; p->y += p->vy*dt; p->z += p->vz*dt; p->vy -= 230*dt; int x = cl(p->x-38, 0, CELLS-1); if (p->x < 40 || p->x > 340) p->vx *= -.4f, p->x = cl(p->x, 40, 340); if (p->y < s->eta[x]+.2f && p->vy < 0) { if (fabsf(p->z) < 10) s->vel[x] += 26*p->r, s->eta[x] += p->r*.6f; if (fabsf(p->z) < 10 || p->age > p->life) { *p = s->drop[--s->nd]; k--; } else p->y = .3f, p->vy *= -.2f, p->vx *= .5f, p->vz *= .5f; } }
}
/* a made-up beat for tests and films; in the app: the ten octaves of what is playing, left and right, 0 to 1 */
static float hs(int n) { unsigned x = n*2654435761u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; return (x & 0xffffff)/16777216.f; }
static float ns1(float x) { int i = floorf(x); float f = x-i; f = f*f*(3-2*f); return hs(i)*(1-f)+hs(i+1)*f; }
__attribute__((unused)) static void beat(Sim *s, float on) {
    float t = s->t, b = t*112/60, kick = expf(-(b-floorf(b))*5.5f), hat = expf(-fmodf(b*2, 1)*7), snare = ((int)floorf(b))%2 ? expf(-(b-floorf(b))*6) : 0, go = sst(on, on+.5f, t);
    static const float a[10][4] = {{.92f, 0, 0, .10f}, {.86f, .06f, 0, .22f}, {.55f, .18f, 0, .40f}, {.24f, .30f, 0, .52f}, {.06f, .44f, 0, .50f}, {0, .52f, .05f, .42f}, {0, .40f, .12f, .40f}, {0, .34f, .30f, .26f}, {0, .16f, .56f, .14f}, {0, .06f, .52f, .08f}};
    for (int i = 0; i < BARS; i++) { const float *k = a[i]; float w = ns1(t*2.7f+i*17.3f)*.7f+ns1(t*6.1f+i*9.7f)*.4f; s->want[i] = go*cl(.08f+1.35f*(k[0]*kick*(.86f+.2f*hs(i+(int)b*31))+k[1]*snare+k[2]*hat*(.7f+.4f*w)+k[3]*(.35f+.9f*w)), .03f, 1); }
}
