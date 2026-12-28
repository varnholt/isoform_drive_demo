// The shape of the car as a distance function: how far is a point from the nearest surface? Metres.
// Shared by the demo (src/realtime.glsl) and the path tracer (design/tunnel.frag); only the right half is described,
// the left one is its mirror image. "d" collects the distance; U(d, distance, material) adds a part.
int M; // material of the nearest part, see docs/how-it-works.md
float CZ; // car z
bool other = false; // the overtaken car: the same model with a taller roof and without the rear wing
bool hollow = false; // set once a ray has passed through a window: the cabin then has an inside

float smx(float a, float b, float k)
{
   float h = max(k - abs(a - b), 0.) / k;
   return max(a, b) + h * h * k * .25;
}

float bx(vec3 p, vec3 b)
{
   p = abs(p) - b;
   return length(max(p, 0.)) + min(max(p.x, max(p.y, p.z)), 0.);
}

float hash(vec2 p)
{
   return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

float noise(vec2 p)
{
   vec2 i = floor(p), f = p - i;
   f *= f * (3. - 2. * f);
   return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + 1.), f.x), f.y);
}

float fbm(vec2 p)
{
   return noise(p) * .5 + noise(p * 2.1) * .25 + noise(p * 4.3) * .125 + noise(p * 9.) * .06;
}

float bend(float z)
{
   return sin(z * .012) * 6.;
}

void U(inout float d, float e, int m)
{
   if (e < d)
      d = e, M = m;
}

// Side lines of the car traced from photos, one height every 0.4 m from the tail (-2.4) to the nose (+2.4):
// middle of the roof and windscreen, middle of the body, and the shoulders over the wheels.
const float ROOF[13] = float[](.88, .975, 1.075, 1.19, 1.28, 1.32, 1.325, 1.265, 1.12, .93, .76, .6, .4);
const float DECK[13] = float[](.965, .985, .95, .90, .88, .88, .88, .88, .89, .875, .79, .67, .50);
const float SHOULDER[13] = float[](.66, .875, .985, 1.01, .955, .90, .88, .875, .90, .955, .92, .785, .57);
#define CURVE(A, z) curve(A[I - 1], A[I], A[I + 1], A[I + 2], f)
const float CX = 1.95; // the lane the car drives in

float curve(float a, float b, float c, float d, float f)
{
   return b + .5 * f * (c - a + f * (2. * a - 5. * b + 4. * c - d + f * (3. * (b - c) + d - a)));
}

float rhomb(vec2 p, vec2 r)
{
   p = pow(abs(p) / r, vec2(1.2));
   return p.x + p.y - 1.;
}

float tailLight(vec2 p)
{
   return min(rhomb(p - vec2(.755, .825), vec2(.200, .060)), rhomb(p - vec2(.40, .83), vec2(.16, .050)));
}

float gap(float d)
{
   return smoothstep(.009, .002, abs(d));
}

float egg(vec3 p, vec3 r)
{
   return (length(p / r) - 1.) * min(r.x, min(r.y, r.z));
}

float limb(vec3 p, vec3 b)
{
   return length(p - b * clamp(dot(p, b) / dot(b, b), 0., 1.));
}

float car(vec3 p)
{ // origin on the road under the middle, +z is forward
   float sx = p.x, gl = 1.;
   if (other)
      p.y -= .13 * smoothstep(.9, 1.45, p.y);
   p.x = abs(p.x);
   float z = p.z, x = p.x, y = p.y, d = 1e9, e, g, f = clamp((z + 2.4) / .4, .5, 11.5);
   int I = int(clamp(f, 1., 10.)), m = 2;
   f -= float(I);
   float roof = CURVE(ROOF, z), arch = exp(-pow(abs(z) - 1.37, 2.) * 6.), door = 1. - arch,
         top = mix(CURVE(DECK, z), CURVE(SHOULDER, z), smoothstep(.36, .76, x)),
         slash = y - .485 + .43 * (z + .88), // the diagonal intake before the rear wheel
       up = max(y - .62, 0.),
         wid = .945 + .05 * arch - (.80 + .55 * smoothstep(-1.4, -2.1, z)) * up * up - .07 * max(z - 1.5, 0.) -
               .14 * pow(max(-1.45 - z, 0.), 2.) -
               .040 * exp(-pow((y - .43) / .13, 2.)) * door * smoothstep(-1.7, -.9, z) -
               .030 * smoothstep(.02, -.02, slash) * smoothstep(.3, -.6, z) * smoothstep(-1.4, -1.1, z) -
               .35 * max(.27 - y, 0.),
         tail = -z - 2.35 + .20 * x * x + .22 * x * x * x * x + .055 * exp(-pow((y - .67) / .10, 2.)) +
                .40 * max(.34 - y, 0.) - .25 * max(y - .88, 0.),
         nose = z - 2.37 + .42 * x * x + .45 * max(y - .50, 0.) + .35 * max(.46 - y, 0.);
   e = smx(smx(y - top, x - wid, .15), smx(max(tail, nose), .17 - y, .05), mix(.05, .15, smoothstep(-1.5, 1., z)));

   // cabin: leaning sides, narrowing towards the tail; it stops inside the body
   float over = y - roof + .10 * x * x,
         side = (x - .80 + .055 * z * z * step(z, 0.) + .11 * max(z - .2, 0.) + .60 * (y - .88)) * .86,
         skin = max(smx(over, side, .12), abs(z) - 2.), c = max(skin, .75 - y);
   if (c < e || hollow)
   {
      m = 3;
      // glass sits a little deeper than the black roof frame around it
      float belt = CURVE(SHOULDER, z) + .022;
      g = max(max(belt - y, y - roof + .095), max(z - 1.02, -1.40 - z));
      g = max(g, .017 - abs(z + .50)); // side windows with the pillar between them
      if (side < over + .01)
         g = z > 0. ? max(side + .075, 0.3 - z) : max(side + 0.12, max(z + 0.7, -1.60 - z));
      c += .007 * smoothstep(0., -.010, g);
      gl = g + .003;
      if (gl < 0.)
         m = 19;
      if (z < -1.63 && side < -.13)
         gl = 1., c += .012 * smoothstep(-.3, .3, sin(z * 75.)), m = 4; // slats below the rear window
   }
   float b = -smx(-e, -c, .018);
   if (hollow && c >= e)
      m = 2;

   // details that follow the surface
   if (m == 2)
   {
      if (z < -1.75)
      {
         g = max(tailLight(p.xy), (z + 1.90) * 4.);
         if (g < 0.)
            m = g > -.09 ? 4 : 7, b += .007 * smoothstep(0., -.12, g);
         g = y - .565 + .022 * smoothstep(.30, .42, x) +
             5.5 * pow(max(x - .72, 0.), 2.); // black bumper with its curved upper edge
         if (g < 0.)
            m = 4, b += .018 * smoothstep(0., -.02, g);
         else
            b += .007 * gap(x - .57 - .22 * (y - .60)) * step(y, .93); // boot lid
         if (abs(y - .492 - .05 * (x - .6)) < .013 && abs(x - .60) < .16 - 1.5 * abs(y - .492) ||
             abs(y - .37) < .013 && x < .11)
            m = 14;
      }
      if (z > 1.)
      {
         vec2 h = vec2(x - .735, z - 1.90);
         h = vec2(dot(h, vec2(.46, -.888)), dot(h, vec2(.888, .46)));
         h.y += .35 * h.x * h.x;
         float t = clamp((h.x + .33) / .70, 0., 1.); // 0 at the blunt front end, 1 at the tip
         g = abs(h.y) - .098 * smoothstep(-.03, .10, t) * pow(1. - t, .65);
         if (t <= 0. || t >= 1.)
            g = .1;
         if (g < 0. && y > .5)
         {
            m = g > -.007 ? 4 : 13;
            b += .010 * smoothstep(0., -.02, g);
            if (g < -.012 && g > -.024 && (h.y > 0. || t < .12) && t < .80)
               m = 8; // light strip along the lower edge
            else if (length(vec2(mod(h.x + .02, .09) - .045, h.y + .012)) < .017 && abs(h.x + .02) < .18)
               m = 10;
         }
         else
         {
            b += .006 * max(gap(z - 2.10 + 0.6 * x * x) * step(x, .50),
                            gap(x - .50 - .10 * (1.95 - z)) * step(z, 1.95) * step(1.1, z) * step(.6, y)); // bonnet
            g = max(x - .27, abs(z - 1.50 - .35 * x * x) - .045);
            if (g < 0.)
               m = 4, b += .03 * smoothstep(0., -0.02, g); // bonnet outlet
            g = y - .415 + 2.0 * pow(max(x - .60, 0.), 1.7); // black lower front
            if (z > 1.85 && g < 0.)
               m = 4, b += .045 * smoothstep(0., -.03, g);
         }
      }
      if (x > .7 && m == 2)
      {
         if (abs(z) < 1.05 && y < .245)
            m = 4; // sill
         g = max(abs(slash - .004) - .040 * smoothstep(-.52, -.85, z), abs(z + .85) - .33);
         if (g < 0.)
            m = 4, b += .05 * smoothstep(0., -.025, g);
         // door seams, bulging to the front and to the back as on the real car
         float u = y - .66;
         g = min(abs(z - 0.85 + (u > 0. ? 2. : .25) * u * u), abs(z + 0.6 - (u > 0. ? 3.0 : .85) * u * u));
         if (y > .24)
         {
            b += .010 * gap(g);
            if (g < .0030)
               m = 4;
         }
         // flush door handle: only its outline and a shallow dip
         g = length(max(abs(vec2(z + .40, y - .665 + .10 * (z + .40))) - vec2(.085, .004), 0.)) - .014;
         b += .007 * gap(g) + .003 * smoothstep(0., -.01, g);
         if (abs(g) < 0.002)
            m = 4;
         // blade from the wheel arch into the door, thick at the wheel, with a rounded tip
         float t = clamp((1.05 - z) / .60, 0., 1.), h = .031 - .017 * t * t;
         g = length(vec2(max(.46 - z, 0.), y - .662 + h - .012 * t)) - h;
         if (g < 0. && z < 1.10)
            m = 4;
         b -= .012 * smoothstep(.004, -.006, g) * step(z, 1.10);
      }
   }
   // wheel arches and the hollow of the diffuser
   vec3 w = vec3(x - .86, y - .36, abs(z) - 1.39);
   float r = length(w.yz);
   b = smx(b, min(.392 - r, x - .5), .012);
   if (r < 0.40 && x > .5)
      m = 4;
   b = smx(b, -bx(p - vec3(0, .235, -2.3), vec3(.80, .075, .25)), .03);
   b = smx(b, -bx(p - vec3(0, .485, -2.3), vec3(.29, .075, .05)), .03);
   if (hollow)
   {
      // roof shell with open windows, a tub cut out of the body, and what sits in it
      g = max(max(abs(skin + .014) - .014, .86 - y), -gl);
      e = max(max(x - .70, .30 - y), abs(z + .18) - 1.12);
      b = max(smx(smx(y - top, x - wid, .15), max(tail, nose), .1), -e);
      M = x < .80 && abs(z) < 1.35 ? 17 : 2;
      if (g < b)
         b = g, M = 3;
      vec3 v = vec3(x - .37, y, z);
      float back = z + .40 + .32 * (y - .6); // the seats lean back
      g = smx(
          smx(abs(back) - .055 - .05 * smoothstep(.10, .24, abs(v.x)), abs(v.x) - .25 + .35 * max(y - .85, 0.), .08),
          y - 1.13, .08);
      g = min(max(g, .40 - y), bx(vec3(v.x, y - .47, z + .12), vec3(.22, .05, .26)) - .04);
      U(b, g * .8, abs(v.x) < .12 ? 18 : 17);
      U(b, smx(bx(vec3(x, y - 0.7, z - .86), vec3(.70, .13, .26)) - .03, .35 - y, .05), 17); // dashboard
      U(b, bx(vec3(x, y - 0.5, z - .1), vec3(.10, .10, .7)) - .02, 17); // centre console
      U(b, bx(vec3(sx, y - .90, z - .60 + .2 * (y - .9)), vec3(.15, .085, .008)), 20); // screen
      v = vec3(sx + .37, y - .80, z - .40);
      v.yz = vec2(v.y * .93 + v.z * .36, v.z * .93 - v.y * .36);
      g = length(vec2(length(v.xy) - .165, v.z)) - .016;
      U(b, min(g, max(max(abs(v.y) - .022, abs(v.x) - .16), abs(v.z) - .012)), 4); // steering wheel
      // DRIVER
      d = min(d, b * .65);
   }
   else
      U(d, b * .65, m);
   // diffuser fins, plates, front lip with its fins, sills
   U(d, bx(vec3(abs(x - .41) - .19, y - .25, z + 2.20 - .34 * x * x), vec3(.007, .09, .13)), 4);
   U(d, bx(p - vec3(0, .485, -2.300), vec3(.25, .053, .010)), 12);
   U(d, bx(p - vec3(0, .165, 2.14 - .40 * x * x), vec3(.90, .010, .24)) * .75, 4);
   U(d, bx(vec3(abs(x - .48) - .13 - .6 * (y - .27), y - .27, z - 2.13 + .28 * x), vec3(.008, .13, .13)) * .8, 4);
   U(d, bx(p - vec3(0, .165, 0), vec3(.955, .010, 1.0)), 4);
   // mirrors
   vec3 q = p - vec3(1.04, .985, .52);
   e = (length(q * vec3(1, 1.9, 1.35 - .5 * q.x)) - .125) * .5;
   U(d, max(e, q.z * -.5 - .04), q.y > -.018 ? 2 : 4);
   U(d, bx(p - vec3(.92, .915 + .1 * (x - .9), .53), vec3(.09, .010, .028)), 4);
   // racing parts: rear wing with end plates on struts
   q = p - vec3(0, 1.205, -2.20);
   e = bx(q + vec3(0, .03 * x * x - .12 * q.z - .5 * q.z * q.z, 0), vec3(1.0, .006, .14)) - .006;
   e = min(e, max(bx(q - vec3(1.02, -.015, -.01), vec3(.004, .062, .135)), dot(q.yz, vec2(-.80, .60)) - .075) - .004);
   e = min(e, bx(q - vec3(.39, -.10, .10 - .7 * q.y - 1.5 * q.y * q.y), vec3(.007, .11, .030)) - .003);
   if (!other)
      U(d, e * 0.8, 4);
   // three blades follow the bumper's surface and sweep up towards the wheel
   e = y - .345 - 1.0 * pow(max(2.17 - z, 0.), 2.);
   e = abs(e - .066 * clamp(round(e / .066), 0., 2.)) - .005;
   U(d, max(max(max(e, b - .030), -b - .02), max(abs(z - 1.975) - .175, .70 - x)) * .6, 4);
   // wheels: tyre with grooves, dished rim with five pairs of ridged spokes, drilled disc, caliper towards the middle
   // of the car
   float th = atan(w.z * sign(z), w.y), tread = smoothstep(.350, 0.36, r);
   e = smx(r - .36, abs(w.x) - 0.13 + .35 * max(r - 0.32, 0.), .035);
   e += tread * (.006 * smoothstep(.006, .002, abs(abs(abs(w.x) - .045) - .022)) +
                 .0025 * smoothstep(.35, .7, sin(th * 64. + w.x * 30.)));
   e += .003 * smoothstep(.003, .001, abs(r - .322));
   U(d, max(e, -max(r - .306, -.09 - w.x)) * .8, 15);
   float a = mod(th - CZ * .17, 1.2566) - .6283, // turns slower than it should, so the spokes stay readable
       face = .030 + .060 * smoothstep(.04, .30, r); // the rim sinks in towards the hub
   vec2 k = r * vec2(cos(a), abs(sin(a))), t0 = vec2(.045, .030), t1 = vec2(.300, .0975) - t0;
   g = length(k - t0 - t1 * clamp(dot(k - t0, t1) / dot(t1, t1), 0., 1.)); // distance to the middle line of a spoke
   float wide = 0.013 + .010 * smoothstep(.16, .05, r) + .006 * smoothstep(.26, .30, r);
   e = max(max(g - wide, w.x - face + .9 * max(g - .0045, 0.)), face - .045 - w.x);
   e = min(e, max(max(r - .066, w.x - .032), -.03 - w.x)); // hub
   e = max(e, -max(length(k - vec2(.058, 0)) - .0125, .004 - w.x)); // pockets for the wheel bolts
   e = max(e, r - .303);
   e = min(e, max(abs(r - .3035) - .0035, abs(w.x) - .092)); // barrel
   e = min(e, length(vec2(r - .303, w.x - 0.09)) - .0065); // outer edge
   U(d, e * .7, 5);
   U(d, max(length(k - vec2(.058, 0)) - .008, abs(w.x - .010) - .010), 10); // bolts
   U(d, max(r - .027, abs(w.x - .026) - 0.01), 10); // centre cap
   float dr = mod(th - CZ * .17 + r * 9., .31415) - .1571;
   e = max(r - 0.22, abs(w.x + .035) - .014);
   e = max(e, .0045 - length(vec2(r * dr, mod(r, .036) - .018)));
   U(d, max(e, .085 - r), 21);
   U(d, max(r - .09, abs(w.x + .035) - .024), 4);
   e = max(max(abs(r - .208) - .046, abs(w.x + .030) - .038), max(abs(w.y - .01) - .125, w.z));
   U(d, (e + .006 * smoothstep(.006, 0., abs(abs(w.y - .01) - .045))) * .8 - .003, 16);
   return d;
}
