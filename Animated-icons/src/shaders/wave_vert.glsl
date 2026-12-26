attribute vec2 position; // standard vertex positions, between [-1, 1]
uniform mat3 tr; // transform matrix to position the icon (including the extra scaling for the maximum potential wave amplitude)
uniform float wave_ampl; // myConfig.fWaveAmplitude

varying vec2 texc;

void main() {
	texc = vec2(position.x * (1.0 + wave_ampl), position.y);
	
	gl_Position = vec4((tr * vec3(position, 1.0)).xy, 0.0, 1.0);
}

