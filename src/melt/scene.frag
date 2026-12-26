#version 310 es
precision highp float; precision highp int; precision highp sampler2D; precision highp samplerCube;
uniform vec4 A[10], D[10];          // bar: height, width, how liquid, how hot; its cap, height when it was hit, height of the cut
uniform sampler2D P, N;             // the liquid: height, speed, heat, slope; noise
uniform samplerCube R;              // the studio
uniform float T, beam, flash, on, top, low; uniform vec2 L, win, turn; uniform vec3 C, B;      // B: the first bar's middle, from bar to bar, half its width
in vec2 uv; layout(location = 0) out vec4 o;
bool lid; vec3 hp, hn; vec2 hs;               // what trace() met: where, which way it faces, how liquid and hot
const float HZ = 8.;                // half the depth of a bar
float xc(int i) { return B.x+B.y*float(i); }
ivec2 near(float x) { int a = int(clamp((x-B.x)/B.y, 0., 9.)); return ivec2(a, min(a+1, 9)); }
vec4 liquid(float x) { vec4 w = textureLod(P, vec2((x-38.)/304., .5), 0.); float e = clamp(min(x-39., 341.-x)*.16, 0., 1.); w.x *= sqrt(e*(2.-e)); return w; }
// only while bars melt or rise: soft shapes that run into each other. For every place (x, y) the square of how far the metal reaches to the front, less than 0 outside
float smax(float a, float b, float k) { float h = max(k-abs(a-b), 0.)/k; return max(a, b)+h*h*k*.25; }
float bar(vec2 p, int i) {
    vec4 a = A[i]; if (a.x < .3) return -90.; float m = a.z, h = (a.x+8.)*.5, hw = B.z*a.y*(1.+m*(.60*exp(-max(p.y, 0.)*.18)-.26*clamp(p.y/max(a.x, 4.), 0., 1.))), r = mix(2.2, min(hw, h)*.97, m);
    vec2 q = abs(vec2(p.x-xc(i)-m*1.3*sin(p.y*.085-T*5.+float(i)*1.7), p.y-a.x+h))-vec2(hw, h)+r; float f = length(max(q, 0.))+min(max(q.x, q.y), 0.)-r; if (f > 0.) return max(-f*(2.*r+f), -90.); float u = max(r+f, 0.), z = (hw-r+sqrt(max(r*r-u*u, 0.)))*HZ/B.z; z = min(z, 10.6); return z*z;
}
float pool(vec2 p) { vec4 w = liquid(p.x); if (w.x < .15) return -90.; float r = 8.+min(.07*w.x, 2.4), y = max(p.y, 0.)/w.x; return max(r*r*(1.-y*y), -90.); }
float goo(vec2 p, ivec2 i) { float m = max(A[i.x].z, A[i.y].z); return smax(smax(bar(p, i.x), bar(p, i.y), 26.*m+.1), pool(p), 34.*m+.1); }
vec2 stuff(vec2 p, ivec2 i) {
    vec2 s = vec2(0); float w = 1e-4; for (int k = 0; k < 2; k++) { int j = k == 0 ? i.x : i.y; float z = exp(clamp(bar(p, j), -40., 25.)*.12), sunk = clamp(1.-A[j].x/max(D[j].y, 1.), 0., 1.), dy = p.y-D[j].z, t = A[j].w*mix(exp(-dy*dy/(18.+900.*sunk)), 1., smoothstep(0., .45, sunk)); s += z*vec2(A[j].z, t); w += z; }
    float z = exp(clamp(pool(p), -40., 25.)*.12); return (s+z*vec2(1, liquid(p.x).z))/(w+z);
}
bool cube(vec3 ro, vec3 inv, vec3 c, vec3 b, float t0, inout float t) { vec3 m = (c-ro)*inv, k = abs(inv)*b, e = m-k, f = m+k; float a = max(max(e.x, e.y), e.z), z = min(min(f.x, f.y), f.z); if (a < z && a > t0 && a < t) { t = a; return true; } return false; }
bool trace(vec3 ro, vec3 rd, float t0, float t1, bool soft) {
    float xa = ro.x+rd.x*t0, xb = ro.x+rd.x*t1, t = t1; int a = near(min(xa, xb)-B.z).x, b = min(near(max(xa, xb)+B.z).y, a+3), m = -1; bool wet = false, cap = false; lid = false; vec3 inv = 1./(rd+vec3(1e-6)), c, h;
    for (int j = a; j <= b; j++) {  // solid bars and the caps: the exact meeting point; rounded edges only in the way they face
        float x = xc(j), y = A[j].x; if (A[j].z > .002) { wet = wet || y > .4; y = -9.; } vec3 k = vec3(x, y*.5-4., 0.), z = vec3(B.z, y*.5+4., HZ);
        if (y > 0. && cube(ro, inv, k, z, t0, t)) { m = j; c = k; h = z; cap = false; } if (D[j].x > A[j].x+4.) { k.y = D[j].x; z = vec3(B.z, 1.7, 5.); if (cube(ro, inv, k, z, t0, t)) { m = j; c = k; h = z; cap = true; } }
    }
    float g = -ro.z/rd.z; vec4 w = liquid(ro.x+rd.x*clamp(g, t0, t1)); bool met = m >= 0, sea = false;
    if (w.x > .12) {                // the liquid: across it is half an ellipse as high as the liquid is there
        float s = g; for (int k = 0; k < (soft ? 3 : 1); k++) { vec2 r = vec2(8.+min(.07*w.x, 2.4), max(w.x, .05)), e = vec2(ro.z, ro.y)/r, d = vec2(rd.z, rd.y)/r; float q = dot(d, d), u = dot(e, d), v = u*u-q*(dot(e, e)-1.); sea = v > 0.; s = (-u-sqrt(max(v, 0.)))/q; if (!sea) s = -u/q; w = liquid(ro.x+rd.x*s); }
        if (sea && s > t0-1. && s < t && ro.y+rd.y*s > -.05) { t = s; met = true; m = -1; } else sea = false;
    }
    if (wet && soft) {
        float xm = ro.x+rd.x*clamp(g, t0, t1), s = max(t0, (10.6-ro.z)/rd.z), ze = min(t, (-10.6-ro.z)/rd.z), y = min(ro.y+rd.y*s, ro.y+rd.y*ze); ivec2 i = near(xm); vec2 far = abs(vec2(xm-xc(i.x), xm-xc(i.y)))-B.z*vec2(A[i.x].y, A[i.y].y)*1.6; bool one = A[i.x].x > .4 && A[i.x].z > .002 && far.x < 7. && y < A[i.x].x+4., two = A[i.y].x > .4 && A[i.y].z > .002 && far.y < 7. && y < A[i.y].x+4.;      // only where a melting bar can be
        if (one || two) {
            float z = 5., q = 0., v = 0.; vec3 p; for (int k = 0; k < 4; k++) { p = ro+rd*((z-ro.z)/rd.z); q = goo(p.xy, i); z = mix(z, sqrt(max(q, 0.)), k == 0 ? 1. : .75); }
            v = (z-ro.z)/rd.z; hp = ro+rd*v; q = goo(hp.xy, i); if (q > 0. && v < t && v > t0-1. && hp.y > -.05) { hn = normalize(vec3(q-goo(hp.xy+vec2(.3, 0.), i), q-goo(hp.xy+vec2(0., .3), i), .6*max(z, .2))); hs = stuff(hp.xy, i); return true; }
        }
    }
    if (!met) return false; hp = ro+rd*t;
    if (sea) { w = liquid(hp.x); w.x = max(w.x, .1); float y = max(hp.y, 0.), r = 8.+min(.07*w.x, 2.4); hn = normalize(vec3(-y*y*w.w/(w.x*w.x*w.x), y/(w.x*w.x), hp.z/(r*r))); hs = vec2(1., w.z); }
    else { vec3 q = hp-c, e = max(abs(q)-h+min(2.2, h.y*.7), 0.); hn = normalize(e*sign(q)+1e-5); hs = vec2(0., A[m].w*.5); lid = cap; } return true;
}
vec3 fire(float t) { return vec3(1., .19, .022)*smoothstep(.04, .5, t)*2.3*t+vec3(1.1, .56, .14)*t*t*t*1.05+vec3(.5, .5, .42)*pow(t, 8.)*1.3; }
vec3 room(vec3 r, float l) { r.xz = mat2(turn.x, turn.y, -turn.y, turn.x)*r.xz; return textureLod(R, r, l).rgb*(.35+.65*on); }
vec3 heatlight(vec3 p, vec3 n) { float h = textureLod(P, vec2((p.x-38.)/304., .5), 5.).z; return vec3(1., .30, .06)*h*.8*(.35+.65*clamp(.45-.55*n.y+.3*n.z, 0., 1.))*exp(-max(p.y, 0.)*.05); }
vec3 lights(vec3 p, vec3 n, vec3 r, float s) {       // the laser on the metal: the cut as a lamp, the beam as a red line in the reflection
    vec3 l = vec3(L, 6.)-p; float d2 = dot(l, l); l *= inversesqrt(d2); vec3 c = vec3(1., .42, .20)*beam/(1.+d2/260.)*(max(dot(n, l), 0.)*.45+1.8*pow(max(dot(r, l), 0.), s))*(1.+.8*flash);
    vec2 w = vec2(L.y, 2.)-p.yz; float b = dot(r.yz, w)/max(dot(r.yz, r.yz), 1e-3); vec3 q = p+r*max(b, 0.); float e = length(q.yz-vec2(L.y, 2.)); if (q.x > L.x && b > 0.) c += vec3(1., .07, .05)*beam*(1.9*exp(-e*e*.35)+.22/(1.+e*e*.12)); return c;
}
vec3 metal(vec3 p, vec3 rd, vec3 n, vec2 s, bool full) {
    if (lid) return vec3(.50, .57, .63)*(.75+.7*max(n.y, 0.))*(.35+.65*on)+(beam > .25 ? lights(p, n, reflect(rd, n), 50.)*.7 : vec3(0));      // two points high: a plain light, a mirror would sparkle
    float m = smoothstep(.05, .7, s.x), f, tz, tf, t1; vec3 w = textureLod(N, vec2(p.x*.0045+T*.03, p.y*.008-T*.05+p.z*.008), 3.).xyz, r, e, b = mix(vec3(.60, .62, .65), vec3(.90, .92, .95), m), c;
    if (m < .99) { vec2 g = textureLod(N, vec2((p.x+p.z)*.021, p.y*.0012), 3.).xy; ivec2 i = near(p.x); float x0 = p.x-xc(i.x), x1 = p.x-xc(i.y); x0 = abs(x0) < abs(x1) ? x0 : x1; n += vec3((g.x-.5)*.10+n.z*n.z*.46*clamp(x0/B.z, -1., 1.), (g.y-.5)*.02, 0.)*(1.-m); }       // a little uneven, and round across; grain finer than the screen's points would only flicker
    n = normalize(n+(w-.5)*.34*m); r = reflect(rd, n); f = pow(1.-max(dot(n, -rd), 0.), 5.); e = room(r, mix(2.4, 2.1, m)); if (m < .5) e = e*.85+room(normalize(r+vec3(.20, .04, 0.)), 3.5)*.35;
    if (full) {                     // what stands next to it, and the floor, show in it
        tz = r.z > 0. ? (10.5-p.z)/r.z : (-10.5-p.z)/r.z; tf = r.y < 0. ? p.y/-r.y : 1e4; t1 = min(min(tz, tf), 34.); vec3 q = p+n*.3;
        if (t1 > 1.2 && abs(r.x) > .16 && trace(q, r, .7, t1, false)) e = mix(e, room(reflect(r, hn), 4.)*.55+fire(hs.y)+heatlight(hp, hn), (1.-smoothstep(16., 34., distance(hp, p)))*mix(.35, 1., max(m, smoothstep(.05, .4, hs.y))));      // a cold neighbour only faintly: its top would be a bright speck
        else if (tf < 1e3) { vec3 z = vec3(p.x+r.x*tf, 0., p.z+r.z*tf); e = mix(e, vec3(.012, .016, .020)+heatlight(z, vec3(0, -1, 0))*.4, exp(-tf*.055)*.92); }
    }
    c = e*(b+(1.-b)*f)*mix(.35, 1., clamp(p.y*.07, 0., 1.))+heatlight(p, n)*b*.9; if (beam > .25) c += lights(p, n, r, mix(50., 62., m))*b;
    if (s.y > .02) {                // glowing: streaks of slag; the form and the mirror stay visible in it
        float skin = textureLod(N, p.xy*vec2(.0045, .017)+vec2(T*.022, w.x*.10), 1.).x*.6+textureLod(N, p.xy*vec2(.013, .035)-vec2(T*.03, w.y*.08), 1.).y*.4, face = max(dot(n, -rd), 0.), t = max(s.y-smoothstep(.30, .75, skin)*mix(.20, .26, smoothstep(.4, 1., s.y)), 0.)*(.70+.30*face);
        c = c*mix(vec3(1.), vec3(.42, .26, .20), smoothstep(.03, .35, t))+fire(t)*(.55+.45*face)*(.80+.45*skin);
    }
    return c;
}
void main() {
    vec3 ro = C, rd = normalize(vec3(uv.x*win.x, uv.y*win.y+low, 0.)-C), c = vec3(0); float k = 1.;
    for (int turn = 0; turn < 2; turn++) {      // the picture itself, then what the polished floor mirrors
        float t0 = max((11.-ro.z)/rd.z, 0.), t1 = (-11.-ro.z)/rd.z, tf = rd.y < 0. ? -ro.y/rd.y : 1e5, te = min(t1, tf); if (te > t0 && min(ro.y+rd.y*t0, ro.y+rd.y*te) < top+2. && trace(ro, rd, t0, te, true)) { vec3 p = hp; c += k*metal(p, rd, hn, hs, turn == 0)*(turn == 0 ? 1. : exp(-p.y*.022)); break; }
        if (turn == 1) break; vec3 q = ro+rd*min(tf, (-70.-ro.z)/rd.z); float h = textureLod(P, vec2((q.x-38.)/304., .5), 5.5).z;
        if (q.y > .01) { c = mix(vec3(.013, .020, .025), vec3(.003, .004, .006), clamp(q.y/90., 0., 1.))*(.4+.6*on)+vec3(1., .26, .05)*h*.085*exp(-q.y*.030)*smoothstep(0., 24., q.y); if (beam > .25) { vec2 e = q.xy-L; float z = smoothstep(-2., 26., q.y); c += z*beam*(vec3(1., .20, .10)*.055/(1.+dot(e, e)/900.)+vec3(1., .05, .04)*.014*smoothstep(-20., 30., e.x)/(1.+e.y*e.y/500.)); } break; }
        float g = textureLod(N, q.xz*vec2(.013, .021), 0.).x; c = vec3(.005, .007, .009)+vec3(.008, .013, .016)*smoothstep(-20., -70., q.z)+vec3(1., .30, .06)*h*.22*exp(-max(abs(q.z)-8., 0.)*.055)*(.7+.6*g); if (beam > .25) { vec2 e = vec2(q.x-L.x, q.z); c += vec3(1., .25, .12)*beam*.16*exp(-L.y*.03)/(1.+dot(e, e)/300.); }
        if (q.z < -10.9) break; ro = q; rd.y = -rd.y; k = (.09+.84*pow(1.-max(rd.y, 0.), 5.))*(.8+.4*g);
    }
    o = vec4(min(c, 24.), 1.);
}
