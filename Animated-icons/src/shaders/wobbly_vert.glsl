attribute vec2 position; // grid points to interpolate in, between 0 and 1

uniform vec2 ctrl_pts[16]; // generated control points
uniform mat3 tr; // transform matrix to position the icon

varying vec2 texc;

void main() {
	texc = vec2(position.x, position.y);
	
	vec2 tmp = vec2(0.0, 0.0);
	
	float u = position.x;
	float v = position.y;
	float u2 = 1.0 - u;
	float v2 = 1.0 - v;
	
	float Bu[4];
	float Bv[4];
	Bu[0] = u2 * u2 * u2;
	Bu[1] = 3.0 * u2 * u2 * u;
	Bu[2] = 3.0 * u2 * u * u;
	Bu[3] =  u * u * u;
	Bv[0] = v2 * v2 * v2;
	Bv[1] = 3.0 * v2 * v2 * v;
	Bv[2] = 3.0 * v2 * v * v;
	Bv[3] = v * v * v;
	
	int i, j;
	for (i = 0; i < 4; i++) for (j = 0; j < 4; j++)
	{
		tmp += Bu[j] * Bv[i] * 2.0 * ctrl_pts[4 * i + j];
	}
	
	gl_Position = vec4((tr * vec3(tmp, 1.0)).xy, 0.0, 1.0);
}

