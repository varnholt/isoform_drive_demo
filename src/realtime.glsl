// Passes: 0 scene, 1 blend with earlier pictures, 2 motion blur, 3 glow, flares and film look
layout(location = 0) uniform vec4 P; // time, time of the picture before, picture number, scene scale
layout(location = 1) uniform vec4 Z; // output width and height, exposure time, seconds since the start
layout(binding = 0) uniform sampler2D NAME; // the team's name and the number plate, drawn by Windows
layout(binding = 1) uniform sampler2D SCENE; // colour and distance
layout(binding = 2) uniform sampler2D MOVE; // where each point of it was one picture ago
layout(binding = 3) uniform sampler2D BLEND; // mixed with the pictures before
layout(binding = 4) uniform sampler2D MOTION;
layout(binding = 5) uniform sampler2D PAST; // BLEND of the picture before
layout(binding = 6) uniform sampler2D LIGHT; // finished light with smaller copies of itself
layout(location = 0) out vec4 O;
layout(location = 1) out vec4 O1;
const float SPIN =
    .279244; // how fast the wheels turn: 220 fifths of a turn per lap. Slower than real, so the spokes stay readable
// CAR
// All positions are relative to the car along the tunnel: +z forward, CZ is how far the car has come.
const float SPEED = 61.875, LOOP = 990.; // one lap of 16 s: everything in the tunnel repeats after this many metres

// noise that repeats: r is the number of cells per lap, or a huge number where it need not repeat
float tile(vec2 p, vec2 r)
{
   vec2 f = fract(p), a = mod(p - f, r), b = mod(p - f + 1., r);
   f *= f * (3. - 2. * f);
   return mix(mix(hash(a), hash(vec2(b.x, a.y)), f.x), mix(hash(vec2(a.x, b.y)), hash(b), f.x), f.y);
}

float dirt(vec2 p, vec2 r)
{
   return tile(p, r) * .5 + tile(p * 2., r * 2.) * .25 + tile(p * 4., r * 4.) * .125 + tile(p * 9., r * 9.) * .06;
}

vec3 ca, cu, cv, cw;
float OZ; // how far ahead of us the overtaken car is
float fo;

// The music has 6 bars per lap: the front view (8 s) and the nose (13.33 s) fall on the first beat of a bar.
// Camera stations: time, eye (from the car), target, zoom. Behind the car, close along its side looking ahead,
// round the nose to the front view, and back at wheel height. Looking ahead also hides that nobody is driving.
const int N = 13;
const float KT[N + 1] = float[](0.0, 2.9, 4.1, 5.2, 6.05, 6.85, 8.0, 11.0, 12.4, 13.3333, 13.95, 14.65, 15.3, 16.);
const vec3 KE[N] = vec3[](vec3(-3.3, 0.42, -7), vec3(-2.5, 0.7, -5.1), vec3(-1.95, 0.66, -2.9), vec3(-1.62, 0.62, -0.7),
                          vec3(-1.7, 0.56, 1.2), vec3(-2.15, 0.5, 3.2), vec3(-2.75, 0.5, 5.3), vec3(-3.3, 0.62, 6.3),
                          vec3(-2.35, 0.44, 3.9), vec3(-1.85, 0.38, 2.2), vec3(-1.64, 0.36, 0.5),
                          vec3(-1.68, 0.36, -1.8), vec3(-2.2, 0.38, -4.1));
const vec4 KA[N] =
    vec4[](vec4(-0.35, 0.85, 0, 2.3), vec4(-0.35, 0.82, 0, 2.2), vec4(-0.85, 0.68, 1.6, 1.6),
           vec4(-0.95, 0.62, 3.8, 1.35), vec4(-0.5, 0.56, 3.6, 1.3), vec4(-0.15, 0.6, 2.1, 1.3),
           vec4(-0.25, 0.68, 0, 2), vec4(-0.25, 0.7, 0, 2.3), vec4(-0.2, 0.58, 1.7, 1.45), vec4(-0.45, 0.5, 2.9, 1.3),
           vec4(-0.85, 0.5, 3.9, 1.35), vec4(-0.95, 0.52, 2.4, 1.4), vec4(-0.65, 0.7, 0.6, 1.8));

void cam(float t)
{
   CZ = mod(t * SPEED, LOOP);
   float c = mod(t, 16.);
   int i = 0;
   while (i < N - 1 && c >= KT[i + 1])
      i++;
   int h = (i + N - 1) % N, j = (i + 1) % N, k = (i + 2) % N;
   float d = KT[i + 1] - KT[i], d0 = KT[h + 1] - KT[h], d1 = KT[j + 1] - KT[j], f = (c - KT[i]) / d,
         g = f * f * (3. - 2. * f);
   float m0 = d * f * (1. - f) * (1. - f), m1 = -d * f * f * (1. - f);
   vec3 a = mix(KE[i], KE[j], g) + m0 * (KE[j] - KE[h]) / (d + d0) + m1 * (KE[k] - KE[i]) / (d + d1);
   vec4 b = mix(KA[i], KA[j], g) + m0 * (KA[j] - KA[h]) / (d + d0) + m1 * (KA[k] - KA[i]) / (d + d1);
   a += .006 * vec3(sin(t * 31.0232275), sin(t * 36.9137137), 0);
   a.x += CX + bend(a.z);
   b.x += CX + bend(b.z);
   OZ = 25. * (5.6 - c); // it does 130 km/h, we do 220: next to us at 5.6 s of every lap
   ca = a;
   fo = b.w;
   cw = normalize(b.xyz - a);
   cu = normalize(cross(vec3(.03 * sin(t * .7854), 1, 0), cw));
   cv = cross(cw, cu);
}

vec2 proj(vec3 p)
{
   p -= ca;
   float z = dot(p, cw);
   return z > 0. ? vec2(dot(p, cu), dot(p, cv)) / z * fo : vec2(99);
}

vec2 jit(float n)
{
   return fract(n * vec2(.7548777, .5698403) + .5) - .5;
}

float ign(vec2 p)
{
   return fract(52.9829189 * fract(dot(p, vec2(.06711056, .00583715))));
}

#if PASS == 0
bool nocar = false;

// The overtaken car, an ordinary saloon: seen only in passing, so it stays simple
float saloon(vec3 p)
{
   p.x = abs(p.x);
   float d = 1e9;
   U(d, bx(p - vec3(0, .55, 0), vec3(.76 - .1 * abs(p.y - .6), .24, 2.1 - .3 * p.x * p.x)) - .13, p.y < .42 ? 4 : 10);
   U(d, (bx(vec3(p.x + .4 * p.y, p.y - 1.1, abs(p.z + .25) + 1.3 * p.y), vec3(1.05, .27, 2.55)) - .07) * .55, 3);
   U(d, max(length(vec2(abs(p.z) - 1.35, p.y - .33)) - .33, abs(p.x - .78) - .12), 15);
   U(d, bx(p - vec3(.62, .72, 2.1), vec3(.17, .05, .06)), 8);
   U(d, bx(p - vec3(.62, .74, -2.1), vec3(.19, .05, .06)), 22);
   return d;
}

float map(vec3 p)
{ // everything but road and ceiling, which are solved exactly
   M = 0;
   float zz = p.z + CZ, e, z, d;
   p.x -= bend(p.z);
   vec3 q = vec3(abs(p.x), p.yz);
   d = 4.95 - q.x;
   if (q.x > 3.6)
   {
      U(d,
        4.86 + .012 * sin(zz * 8.9995523) + .05 * tile(vec2(zz, p.y) * vec2(.9, .35), vec2(891, 1e5)) - q.x +
            9. * step(3.9, p.y),
        11);
      U(d, bx(vec3(q.x - 5., p.y - 3.95, 0), vec3(.22, .05, 1.)), 10);
      U(d, bx(vec3(q.x - 5., p.y, 0), vec3(.75, .16, 1.)) - .02, 0);
      z = mod(zz, 66.) - 33.;
      e = length(vec2(q.x - 4.35, p.y - 4.35)) - .33;
      U(d, max(max(e, -.05 - e), abs(z) - .9), 10);
      z = mod(zz, 45.) - 12.;
      U(d, bx(vec3(q.x - 4.8, p.y - 2.5, z), vec3(.09, .2, .4)), 9);
   }
   else
      d = min(d, 4.0 - q.x + .25);
   z = mod(zz, 5.) - 2.5;
   float x = abs(q.x - 2.45) - 1.15;
   U(d, bx(vec3(abs(x) - .17, p.y - 4.97, z), vec3(.075, .03, .62)), 6);
   q = p - vec3(-CX, 0, OZ);
   e = bx(q - vec3(0, .7, 0), vec3(1., .8, 2.4));
   if (e < .3)
   {
      int m = M;
      e = saloon(q);
      if (e < d)
         d = e;
      else
         M = m;
   }
   else
      d = min(d, e);
   if (!nocar)
   {
      q = p - vec3(CX, 0, 0);
      e = bx(q - vec3(0, .65, 0), vec3(1.2, .75, 3.));
      if (e < .3)
      {
         int m = M;
         e = car(q);
         if (e < d)
            d = e;
         else
            M = m;
      }
      else
         d = min(d, e);
   }
   return d;
}

float leave; // where the ray leaves the box around the car

bool carbox(vec3 o, vec3 r)
{ // can this ray touch the car at all? (room for the bend of the tunnel)
   o -= vec3(CX + bend(0.), .70, 0);
   vec3 k = vec3(1.62, .95, 2.85), n = -o / r, s = abs(k / r), a = n - s, b = n + s;
   leave = min(min(b.x, b.y), b.z);
   return max(max(a.x, a.y), a.z) < leave && leave > 0.;
}

float march(vec3 o, vec3 r, float m)
{
   nocar = !hollow && !carbox(o, r);
   float t = .01, d, f = r.y < 0. ? -o.y / r.y : (5. - o.y) / r.y;
   f = min(f, m);
   for (int i = 0; i < 120 && t < f; i++)
   {
      d = map(o + r * t);
      if (d < .0007 * t + .0004)
         return t;
      t += d * .92;
   }
   M = f < m ? r.y < 0. ? 1 : 0 : -1;
   return f;
}

vec3 nor(vec3 p, float t)
{
   if (M == 1)
      return vec3(0, 1, 0);
   if (M == 0 && p.y > 4.99)
      return vec3(0, -1, 0);
   float h = max(.0015, .0006 * t);
   vec3 n = vec3(0);
   for (int i = 0; i < 4; i++)
   {
      vec3 e = vec3(i & 1, i >> 1, i % 3 > 0) * 2. - 1.;
      n += e * map(p + e * h);
   }
   return normalize(n);
}

float occ(vec3 p, vec3 n, float j)
{ // how open the surroundings are, 0..1
   float s = 0., w = .55, h = .05 + .05 * j;
   vec3 v = normalize(n + vec3(0, .35, 0));
   for (int i = 0; i < 5; i++)
   {
      vec3 q = p + v * h;
      float d = min(min(map(q), q.y), 5. - q.y);
      s += w * max(0., 1. - d / h);
      w *= .62;
      h *= 2.0;
   }
   return clamp(1. - s * .85, 0., 1.);
}

uint S;

// how much of a lamp in direction l a rough surface mirrors
float shine(vec3 n, vec3 l, vec3 r, float a)
{
   float u = dot(n, normalize(l - r));
   u = u * u * (a - 1.) + 1.;
   return a / (u * u) / max(.15, dot(n, -r));
}

float R1()
{
   S = S * 747796405u + 1u;
   return float(S ^ S >> 15) / 4294967296.;
}

vec3 ball()
{
   float u = 6.2832 * R1(), z = 2. * R1() - 1.;
   return vec3(sqrt(1. - z * z) * vec2(cos(u), sin(u)), z);
}

const vec3 WARM = vec3(1., .93, .80);

// One surface point: its own glow plus the light it sends back towards the viewer. k returns the mirror share.
vec3 shade(vec3 p, vec3 r, float t, int m, vec3 n, float ao, out float k, bool first)
{
   vec3 q = p;
   q.x -= bend(p.z);
   float zz = p.z + CZ, far = smoothstep(3., 25., t), ro = .6, f0 = .03, x = abs(q.x);
   k = 0.;
   if (m == 6)
      return WARM * 22.;
   if (m == 8)
      return vec3(9., 10., 12.);
   if (m == 22)
      return vec3(4., .045, .03);
   if (m == 9)
   {
      vec2 u = vec2(abs(mod(zz, 45.) - 12.), q.y - 2.5);
      return u.x < .26 && abs(u.y) < .05 || u.x < .07 && u.y > 0. && u.y < .2 ? vec3(2.) : vec3(.05, 1.5, .45);
   }
   if (m == 7)
   {
      float k = tailLight(vec2(abs(q.x - CX), q.y));
      return vec3(4., .045, .03) * (.035 + 1.5 * smoothstep(.060, .025, abs(k + .27)) + .25 * smoothstep(-.35, -.6, k) +
                                    1.2 * smoothstep(0.005, .0025, abs(q.y - .828)) * step(k, -.45));
   }
   vec3 a = vec3(.33, .31, .29), c = vec3(0), sp = vec3(0), pick = c, pick2 = c;
   float sum = 0.;
   if (m == 0)
      a *= .22 * (.55 + .6 * dirt(vec2(zz, p.y) * vec2(.6, 1.7) + p.x * .3, vec2(594, 1e5)));
   if (m == 11)
   {
      a = mix(vec3(.50, .50, .49), vec3(.42, .28, .035), step(.68, fract(zz / 11.))) *
          (.12 + .75 * dirt(vec2(zz, p.y) * vec2(.6, 1.7) + q.x * .3, vec2(594, 1e5))) *
          (.75 + .25 * (1. - far) * sin(p.y * 70.) * sin(zz * 60.0012464)) * smoothstep(-.6, 1.2, p.y);
      if (abs(fract(zz / 2.2) - .5) > .494)
         a *= .3;
      ro = 0.4;
      f0 = .12;
   }
   if (m == 1)
   {
      float h = mix(tile(vec2(q.x, zz) * 90., vec2(1e5, 89100)), .5, far),
            b = dirt(vec2(q.x, zz) * vec2(1.6, .1212121), vec2(1e5, 120));
      a = vec3(.034, .035, .038) * (.55 + .9 * b) * (.72 + 0.6 * h);
      if (x < .085 || abs(x - 3.95) < .07)
         a = vec3(.62) * (.65 + .4 * h);
      ro = .5;
      f0 = .03;
   }
   if (m == 2)
      a = vec3(.80, .17, .008), ro = .02, f0 = .07;
   if (m == 3)
      a = vec3(.004), ro = 0., f0 = .07;
   if (m == 13)
      a = vec3(.010, .012, .014), ro = 0., f0 = .09;
   if (m == 21)
      a = vec3(.30), ro = .4, f0 = .4;
   if (m == 17)
      a = vec3(.045, .045, .05);
   if (m == 18)
      a = vec3(.55, .13, .015), ro = .5;
   if (m == 19)
      a = vec3(0), ro = 0., f0 = .05;
   if (m == 20)
      a = vec3(.02), ro = .05, f0 = .05;
   if (m == 14)
      a = vec3(.35, .008, .008), ro = .1;
   if (m == 15)
      a = vec3(.018), ro = 0.6;
   if (m == 16)
      a = vec3(.75, .40, .01), ro = .2;
   if (m == 4)
      a = vec3(.014), ro = .22, f0 = 0.04;
   if (m == 5)
      a = vec3(.045, 0.05, .05), ro = .38, f0 = .14;
   if (m == 10)
      a = vec3(0.3), ro = .35, f0 = .35;
   if (m == 12)
      a = q.x < CX - .225 ? vec3(.01, .05, .4)
                          : vec3(.7 - .68 * textureLod(NAME,
                                                       vec2((q.x - CX) * 2500. + 520., (q.y - .485) * 1330. + 226.) /
                                                           vec2(2048, 512),
                                                       log2(t))
                                                .x); // number plate
   float F = f0 + (1. - f0) * pow(1. - max(dot(n, -r), 0.), 5.) * (1. - ro);
   if (ro < .03 || m == 1 && first)
      k = F;
   // the lamps around this point: four rows, five fittings each
   float z0 = (floor(zz / 5.) + .5) * 5. - zz, al = ro * ro + .03, a2 = al * al;
   for (int i = 0; i < 20; i++)
   {
      vec3 l = vec3(vec4(-3.6, -1.3, 1.3, 3.6)[i & 3] - q.x, 4.94 - q.y, z0 + float((i >> 2) - 2) * 5.);
      float zl = clamp(0., l.z - .62, l.z + .62);
      l.z = mix(l.z, zl, .6);
      float d2 = dot(l, l) + .05;
      l /= sqrt(d2);
      float g = max(dot(n, l), 0.) * max(l.y, 0.) / d2;
      c += g;
      sum += g;
      if (first)
      {
         if (R1() * sum < g)
            pick = l * sqrt(d2);
         if (R1() * sum < g)
            pick2 = l * sqrt(d2);
      }
      if (ro > .1 && m != 1)
         sp += g * .25 * shine(n, l, r, a2);
   }
   c *= WARM * 2.591;
   sp *= WARM * 2.591 * F;
   if (first)
   { // shadow of the car: look towards lamps picked by how much light they give
      int rays = m > 1 && m != 11 ? 2 : 1;
      float open = 1.; // two on the car itself, where grain would show
      if (sum > 0. && !hollow)
         for (int i = 0; i < rays; i++)
         {
            vec3 l = (i < 1 ? pick : pick2) + vec3((R1() - .5) * 0.5, 0, (R1() - .5) * 1.24),
                 o = p + n * (.004 + .0008 * t);
            float e = length(l);
            l /= e;
            e = min(e - .1, (5. - o.y) / max(l.y, .01));
            if (carbox(o, l) && (e = min(e, leave), march(o, l, e) < e - .01))
               open -= 1. / float(rays);
         }
      c *= open;
   }
   else
      c *= mix(ao, 1., .1);
   // light that has bounced off walls and road
   c += vec3(.42, .38, .31) * mix(.22, .72, .5 + .5 * n.y) * ao;
   // the car's own lights on their surroundings
   vec3 v = q - vec3(CX, .6, 2.2);
   if (v.z > 0.)
   {
      float e = length(v);
      c += vec3(9., 10., 12.) * 6. * smoothstep(.55, .0, length(v.xy / vec2(1.6, 1.) + vec2(0, .06 * e)) / e) *
           max(dot(n, -v / e), 0.) / (1. + e * e);
   }
   v = vec3(CX + clamp(q.x - CX, -.75, .75), .83, -2.45) - q;
   if (v.z > 0.)
   {
      float e = dot(v, v) + .06;
      vec3 l = v / sqrt(e);
      vec3 red = vec3(1., .012, .008) * max(dot(n, l), 0.) * max(l.z, 0.) / e;
      c += red * .14;
      if (ro > .1 && m != 1)
         sp += red * F * .12 * shine(n, l, r, a2);
   }
   return a * c * (1. - F) + sp * ao;
}

float cover(float d, float b, float w)
{
   return max(0., min(d + w, b) - max(d - w, -b)) / w * .5;
} // share of d-w..d+w inside -b..b

void main()
{
   vec2 R = floor(Z.xy * P.w);
   S = uint(gl_FragCoord.x) * 1973u + uint(gl_FragCoord.y) * 37940992u + uint(P.z) * 26699u;
   R1();
   S ^= S >> 15;
   R1();
   cam(P.x);
   vec2 u = (2. * (gl_FragCoord.xy + jit(P.z)) - R) / R.y;
   vec3 r = normalize(cu * u.x + cv * u.y + cw * fo), o = ca, th = vec3(1), c = vec3(0), ro, rr, rt = vec3(0),
        fog = vec3(.045, .043, .038);
   float wide = 0., j = ign(gl_FragCoord.xy + 5.588238 * mod(P.z, 64.)), t0 = 0., k;
   int m0 = 0;
   bool own = false;
   vec3 p0;
   // seen directly, then through a window, then in the paint or glass
   for (int b = 0; b < 3; b++)
   {
      float t = march(o, r, 190.), f = exp(-t * .012);
      if (M < 0)
      {
         c += th * fog;
         if (b == 0)
            t0 = t, p0 = o + r * t;
      }
      else
      {
         vec3 p = o + r * t;
         int m = M;
         if (b == 0)
         {
            t0 = t;
            p0 = p;
            m0 = m;
            own = abs(p.z) < 2.7 && p.x - bend(p.z) > 0. && (m > 1 && m != 6 && m != 9 && m != 11 && (m != 10 || p.y < 1.6));
         }
         vec3 n = nor(p, t);
         bool lit = m > 5 && m < 10 || m > 21;
         float ao = lit ? 1. : b == 2 ? 1. : hollow ? .45 : occ(p, n, j);
         vec3 e = shade(p, r, t, m, n, ao, k, b == 0);
         if (b == 2)
         {
            float h = 1. + (m0 == 1 ? .45 + .1 * t0 : .05) * 22.;
            if (p.y > 4.9)
            { // lamps: how much of them this pixel sees, since they are often narrower than a pixel
               float w = wide * t + .01;
               e = vec3(.02) + WARM * 22. / h * cover(abs(abs(abs(p.x - bend(p.z)) - 2.45) - 1.15) - .17, .075, w) *
                                   cover(mod(p.z + CZ, 5.) - 2.5, .62, w);
            }
            else
               e /= 1. + (h - 1.) / 22. * max(e.x, max(e.y, e.z));
         }
         c += th * (fog * (1. - f) + f * e);
         if (b == 0 && k > 0.)
         {
            rt = th * f * k * (m == 1 ? 1. : mix(.35, 1., ao));
            ro = p + n * .006;
            wide = .0035 * t0 / max(.1, dot(n, -r));
            rr = reflect(r, n);
            if (m == 1)
            {
               rr = normalize(rr + ball() * .25 * R1());
               rr.y = abs(rr.y);
            }
         }
         if (b == 0 && m == 19)
         {
            th *= f * (1. - k) * vec3(.40, .44, 0.5);
            hollow = true;
            o = p + r * .012;
            continue;
         }
      }
      if (b == 2 || rt.x + rt.y + rt.z < .002)
         break;
      b = 1;
      hollow = false;
      th = rt;
      o = ro;
      r = rr;
   }
   // where was this point one picture ago?
   float cz = CZ, oz = OZ, s = p0.x - bend(p0.z);
   vec2 now = proj(p0);
   vec3 p1 = p0;
   float dn = dot(p0 - ca, cw);
   cam(P.y);
   float adv = cz - CZ;
   if (adv < 0.)
      adv += LOOP;
   if (!own)
      p0.z += adv * (s < -.8 && s > -3. && abs(p0.z - oz) < 2.4 && p0.y > .02 ? .404 : 1.); // the other car follows us
   else
   { // wheels turn
      float a = adv * SPIN, z = 1.39 * sign(p0.z);
      vec2 q = vec2(p0.y - .36, p0.z - z);
      if (length(q) < .31 && abs(s - CX) > .6 && m0 != 16 && m0 != 2)
         p0.yz = vec2(.36, z) + q * cos(a) + vec2(q.y, -q.x) * sin(a);
   }
   p0.x = s + bend(p0.z);
   // road that passes under the camera was behind it one picture ago: follow it only part of the way
   float dp = dot(p0 - ca, cw), part = dp < dn * .4 ? clamp(dn * .6 / (dn - dp), .01, 1.) : 1.;
   vec2 v = (now - proj(mix(p1, p0, part))) / part * vec2(Z.y / Z.x, 1) * .5;
   O = vec4(min(c, vec3(30.)), t0);
   O1 = vec4(v, own ? 1. : 0., 0);
}
#endif

#if PASS == 1
vec3 enc(vec3 c)
{
   return c / (1. + max(c.x, max(c.y, c.z)));
}

vec3 dec(vec3 c)
{
   return c / max(1. - max(c.x, max(c.y, c.z)), .001);
}

vec3 hist(vec2 u)
{ // sharp lookup into the picture before
   vec2 s = Z.xy, p = u * s, c = floor(p - .5) + .5, f = p - c;
   vec2 w0 = f * (-.5 + f * (1. - .5 * f)), w1 = 1. + f * f * (-2.5 + 1.5 * f), w2 = f * (.5 + f * (2. - 1.5 * f)),
        w3 = f * f * (-.5 + .5 * f), w = w1 + w2;
   vec2 a = (c - 1.) / s, b = (c + w2 / w) / s, d = (c + 2.) / s;
   vec3 r = textureLod(PAST, b, 0.).xyz * w.x * w.y;
   float q = w.x * w.y;
   r += textureLod(PAST, vec2(b.x, a.y), 0.).xyz * w.x * w0.y + textureLod(PAST, vec2(b.x, d.y), 0.).xyz * w.x * w3.y +
        textureLod(PAST, vec2(a.x, b.y), 0.).xyz * w0.x * w.y + textureLod(PAST, vec2(d.x, b.y), 0.).xyz * w3.x * w.y;
   q += w.x * (w0.y + w3.y) + w.y * (w0.x + w3.x);
   return max(r / q, 0.);
}

void main()
{
   vec2 u = gl_FragCoord.xy / Z.xy, R = floor(Z.xy * P.w), p = u * R - jit(P.z);
   ivec2 i = ivec2(floor(p));
   vec3 s = vec3(0), m = s, q = s, lo = vec3(9), hi = s;
   float w = 0., near = 1e9;
   vec3 v = s;
   for (int y = -1; y < 2; y++)
      for (int x = -1; x < 2; x++)
      {
         ivec2 k = clamp(i + ivec2(x, y), ivec2(0), ivec2(R) - 1);
         vec4 a = texelFetch(SCENE, k, 0);
         vec3 c = enc(a.xyz);
         vec2 d = vec2(k) + .5 - p;
         float g = exp(-dot(d, d) * 2.2 / max(P.w * P.w, .3) * .6);
         s += c * g;
         w += g;
         m += c;
         q += c * c;
         lo = min(lo, c);
         hi = max(hi, c);
         if (a.w < near)
            near = a.w, v = texelFetch(MOVE, k, 0).xyz;
      }
   s /= w;
   m /= 9.;
   q = sqrt(max(q / 9. - m * m, 0.));
   vec2 h = u - v.xy;
   float al = mix(v.z > .5 ? .06 : .09, .16, clamp(length(v.xy * Z.xy) / 30., 0., 1.));
   vec2 d = u * R - jit(P.z);
   d = fract(d) - .5;
   al *= mix(1., exp(-dot(d, d) * 4.) * 1.4, .7);
   if (h != clamp(h, 0., 1.))
      al = 1.;
   vec3 o = hist(h);
   float e = v.z > .5 ? mix(4., 1.5, clamp(length(v.xy * Z.xy) / 6., 0., 1.))
                      : 1.5; // the car hardly moves in the picture: trust the past more
   o = clamp(o, m - e * q, m + e * q);
   if (e < 2.)
      o = clamp(o, lo, hi);
   O = vec4(mix(o, s, al), v.z);
   O1 = vec4(v, near);
}
#endif

#if PASS == 2
// also keeps a copy of the blended picture for the next round
void main()
{
   vec2 u = gl_FragCoord.xy / Z.xy;
   vec4 v = textureLod(MOTION, u, 0.);
   vec2 s = v.xy * Z.z / max(P.x - P.y, 1e-4);
   float l = length(s * Z.xy);
   s *= min(1., Z.x * .12 / max(l, 1.));
   l = min(l, Z.x * .12);
   vec3 c = vec3(0);
   float w = 0., j = ign(gl_FragCoord.xy + 5.588238 * mod(P.z, 64.));
   int n = l < .7 ? 1 : int(clamp(l * .6, 4., 20.));
   for (int i = 0; i < n; i++)
   {
      vec2 h = n < 2 ? u : u + s * ((float(i) + j) / float(n) - .5);
      vec4 a = textureLod(BLEND, clamp(h, vec2(0), vec2(1)), 0.);
      float g = abs(a.w - v.z) > .5 || h != clamp(h, 0., 1.) ? 0. : 1.;
      a.xyz = a.xyz / max(1. - max(a.x, max(a.y, a.z)), .12);
      c += a.xyz * g;
      w += g;
   }
   if (w < .5)
   {
      c = textureLod(BLEND, u, 0.).xyz;
      c /= max(1. - max(c.x, max(c.y, c.z)), .12);
      w = 1.;
   }
   O1 = vec4(c / w, v.z);
   O = textureLod(BLEND, u, 0.);
}
#endif

#if PASS == 3
vec3 soft(vec2 u, float l)
{
   vec2 s = vec2(textureSize(LIGHT, int(l))), p = u * s - .5, f = fract(p);
   p -= f;
   vec2 a = f * f, b = a * f, w3 = b / 6., w1 = (4. - 6. * a + 3. * b) / 6., g = w1 + (1. - f) * (1. - f) * (1. - f) / 6., h = 1. - g;
   vec2 x = (p + w1 / g - .5) / s, y = (p + 1.5 + w3 / h) / s;
   return (textureLod(LIGHT, x, l).xyz * g.x + textureLod(LIGHT, vec2(y.x, x.y), l).xyz * h.x) * g.y +
          (textureLod(LIGHT, vec2(x.x, y.y), l).xyz * g.x + textureLod(LIGHT, y, l).xyz * h.x) * h.y;
}

float line(vec2 p, vec2 b)
{
   return length(p - b * clamp(dot(p, b) / dot(b, b), 0., 1.));
}

float bow(vec2 p, float h)
{
   return abs(max(length(vec2(max(p.x, 0.), p.y)) - h, -0.2 - p.x));
} // the round part of D and R

float title(vec2 p)
{ // distance to the strokes of DRIVE, 0.8 high
   float d = min(bow(p + vec2(1.6, 0), .4), bow(p + vec2(.72, -.19), .21));
   d = min(d, min(line(p + vec2(.94, .4), vec2(0, .8)), line(p + vec2(.72, .02), vec2(.21, -.38))));
   d = min(d, line(p + vec2(.22, .4), vec2(0, .8)));
   d = min(d, line(vec2(abs(p.x - .36), p.y + .4), vec2(.30, .8)));
   p.x -= 1.;
   d = min(d, line(p + vec2(0, .4), vec2(0, .8)));
   return min(d, line(vec2(p.x, abs(abs(p.y) - .2) - .2), vec2(.42, 0)));
}

// The team's logo, made by logo.py: corners on a triangular grid, 32*(across+6)+row+2, 0 lifts the pen
const int CORNER[45] =
    int[](40, 104, 302, 366, 335, 368, 213, 48, 79, 46, 110, 141, 174, 112, 211, 304, 106, 42, 73, 40, 0, 67, 131, 193,
          259, 323, 292, 325, 261, 195, 133, 69, 100, 67, 0, 176, 207, 240, 209, 176, 0, 168, 232, 201, 168);

float logo(vec2 p, float apart)
{
   float d = 1e3, s = 1.;
   for (int k = 0; k < 3; k++)
   {
      for (int i = 0; i < 44; i++)
         if (CORNER[i] * CORNER[i + 1] > 0)
         {
            vec2 a = vec2(float(CORNER[i] / 32 - 6) * .57735, float(CORNER[i] & 31) - 8.3333),
                 b = vec2(float(CORNER[i + 1] / 32 - 6) * .57735, float(CORNER[i + 1] & 31) - 8.3333) - a,
                 w = p - a - vec2(0, apart);
            d = min(d, line(w, b));
            if ((w.y > 0.) != (w.y > b.y) && w.x < b.x * w.y / b.y)
               s = -s;
         }
      p = vec2(-.5 * p.x - .866025 * p.y, .866025 * p.x - .5 * p.y);
   }
   return s * d;
}

vec3 flare(vec2 u, vec2 l, vec3 c, float w)
{
   if (l.x > 9.)
      return vec3(0);
   vec2 d = u - l;
   float r = length(d);
   vec3 o = c * (.006 / (r * r + .004) + .10 * exp(-abs(d.y) * 170.) * exp(-abs(d.x) * 1.6) * vec3(.5, .8, 1.6));
   for (float i = 0.; i < 5.; i++)
   {
      float a = length(u + l * (i * .45 - .5));
      o += c * .010 * smoothstep(.06 + .05 * i, .05 + .045 * i, a) * (vec3(.6) + .4 * cos(i * 2. + vec3(0, 2, 4)));
   }
   return o * w;
}

void main()
{
   vec2 u = gl_FragCoord.xy / Z.xy, e = (2. * gl_FragCoord.xy - Z.xy) / Z.y, k = u * 2. - 1.;
   vec4 a = textureLod(LIGHT, u, 0.);
   vec3 c = a.xyz, g = vec3(0);
   if (a.w < .5)
   {
      c = g;
      for (int i = 0; i < 4; i++)
         c += textureLod(LIGHT, u + (vec2(i & 1, i >> 1) - .5) * 1.2 / Z.xy, 0.).xyz * .25;
   } // the blurred background may be a touch softer
   for (float i = 2.; i < 8.; i++)
      g += soft(u, i) * vec3(1.05, 1., .95);
   c += g * .017;
   cam(P.x);
   float fr = -cw.z;
   for (float i = -1.; i < 2.; i += 2.)
   {
      if (fr > 0.)
         c += flare(e, proj(vec3(CX + bend(2.) + i * .71, .74, 1.98)), vec3(.8, .9, 1.), fr * .22);
      else
         c += flare(e, proj(vec3(CX + bend(-2.) + i * .75, .825, -2.25)), vec3(1., .08, .03), -fr * .06);
   }
   // opening: the team's logo on black, then the light comes up and the title drives in from the left on the fifth bar,
   // brakes, waits, and has left to the right when the lap is over. Blurred by adding up where it is during a long
   // exposure.
   float s = Z.w;
   c *= smoothstep(6.6, 8.2, s);
   if (s < 8.)
   {
      // three thirds spin in and lock on the second bar, the name opens from the middle, and we fly through to meet the
      // front view
      float q = max(0., 2.667 - s) / 3., b = max(0., s - 2.667), h = max(0., s - 6.667) * .5;
      vec2 g = e / (1. + .012 * s + 45. * h * h * h), p = (g - vec2(0, .13)) * 30.;
      float a = q * q * 7., w = 60. / Z.y;
      p = p * cos(a) + vec2(p.y, -p.x) * sin(a);
      c += mix(vec3(0.5, .8, 1.), vec3(.1, 0.2, .75), min(1., length(p) / 14.)) * smoothstep(.5, 1.4, s) *
           smoothstep(8., 7.3, s) *
           (1. + 4. * step(2.667, s) * exp(-4. * b) + 3. * exp(-pow(g.x * 4. + g.y - b * 5. + 10., 2.))) *
           max(smoothstep(w, -w, logo(p, q * q * 50.)),
               texture(NAME, vec2(g.x * 1346. + 978., g.y * 1346. + 932.) / vec2(2048, 512)).x *
                   step(abs(g.x), b * .9) * step(-.44, g.y));
   }
   if (s > 8. && s < 16.2)
      for (float i = ign(gl_FragCoord.xy); i < 20.; i++)
      {
         vec2 p = (e + vec2(.236 * Z.x / Z.y, .5)) * 1.7;
         float h = s + i * .0025;
         p.y -= .09 * p.x; // golden ratio: the middle 38% from the left, the top edge 62% down; rising a little
         p.x -= .22 * p.y + 6. * (pow(max(h - 14.7, 0.) * .8, 3.) - pow(max(11.9 - h, 0.) * .75, 3.));
         h = title(p);
         c += vec3(1., .08, .42) * max(0., .001 / (h + .012) - .0015) +
              vec3(1., .2, .5) * .13 * smoothstep(.035, .015, h);
      }
   c *= 1.9 * (1. - .25 * dot(k, k));
   c = pow(clamp(c * (2.5 * c + .03) / (c * (2.43 * c + .59) + .14), 0., 1.), vec3(1. / 2.2));
   c += (hash(gl_FragCoord.xy + mod(P.z, 97.) * 3.7) - .5) * .022;
   O = vec4(c, 1);
}
#endif
