precision highp float;

uniform sampler2D tex;
uniform float aa;
varying vec2 texc; // coordinates between [-1, 1]

uniform float wave_pos; // wave y position (in texture coordinates, i.e. between [0; 1])
uniform float wave_ampl; // myConfig.fWaveAmplitude
uniform float wave_width; // wave width (in texture coordinates)

const float pi = 3.141592654f;

void main()
{
	float s = 1.0;
	float y = (texc.y - wave_pos) / wave_width;
	if (y > -1.0 && y < 1.0)
		s += wave_ampl * cos (y * pi / 2.0);
	float x = texc.x / s;
	if (x < -1.0 || x > 1.0) discard;
	
	gl_FragColor = aa * texture2D(tex, 0.5 * (1.0 + vec2(x, -1.0 * texc.y)));
}

