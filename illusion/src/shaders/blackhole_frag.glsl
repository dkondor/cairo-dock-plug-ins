precision highp float;

uniform sampler2D tex;
uniform float aa;
varying vec2 texc;

uniform float t; // current time (absolute)
// blackhole parameters
uniform float a; // attraction parameter
uniform float omega; // rotation speed
uniform float T; // maximum time

void main() {
	// convert to polar coordinates (from the center in 0.5, 0.5)
	vec2 tmp = texc - vec2(0.5, 0.5);
	float r = length(tmp); // max length is sqrt(2) / 2
	float th = 0.0;
	if (r > 0.0001) th = atan (tmp.y, tmp.x);
	
	th -= omega * t * 0.001 * (1.0 - r * (1.0 - 0.5 * t / T));
	r = pow (r, 1.0 / (1.0 + a * t / T));
	if (r > 0.7071) discard;
	
	vec2 c2 = r * vec2(cos(th), sin(th)) + vec2(0.5, 0.5);
	if (c2.x < 0.0 || c2.x > 1.0 || c2.y < 0.0 || c2.y > 1.0) discard;
	gl_FragColor = aa * texture2D(tex, c2);
}

