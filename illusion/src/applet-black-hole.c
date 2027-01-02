/**
* This file is a part of the Cairo-Dock project
*
* Copyright : (C) see the 'copyright' file.
* E-mail    : see the 'copyright' file.
*
* This program is free software; you can redistribute it and/or
* modify it under the terms of the GNU General Public License
* as published by the Free Software Foundation; either version 3
* of the License, or (at your option) any later version.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
* You should have received a copy of the GNU General Public License
* along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "applet-struct.h"
#include "applet-black-hole.h"

/*
#define SPIRAL_NB_PTS 31  // 1+2*15

static inline void _calculate_grid (CDIllusionData *pData)
{
	double fOmega0 = 2*G_PI*myConfig.fBlackHoleRotationSpeed;
	double r, R = sqrt(2)/2;
	double T = myConfig.iBlackHoleDuration;
	double t = pData->fTime;
	double a = myConfig.iAttraction;
	
	int i, j, n=0;
	CDIllusionBlackHole *pPoint;
	for (j = 0; j < SPIRAL_NB_PTS; j ++)
	{
		for (i = 0; i < SPIRAL_NB_PTS; i ++)
		{
			pPoint = &pData->pBlackHolePoints[n];
			r = pPoint->r0;
			r = pow (r / R, 1 + a*t/T) * R;  // effet "trou noir".
			pPoint->fTheta = pPoint->fTheta0 + fOmega0 * t * 1e-3 * (1 - (r / R) * (1 - .5 * t / T));  // w = w0 - k(t)*r, avec k tel que w(R,0) = 0 et w(R,T) = w0.
			pPoint->x = r * cos (pPoint->fTheta);
			pPoint->y = - r * sin (pPoint->fTheta);  // le (-) est la pour palier a l'inversion de la texture par cairo.
			
			n ++;
		}
	}
}

static inline void _update_coords (CDIllusionData *pData)
{
	//g_print ("%s ()\n", __func__);
	int i, j, n=0;  // parcours des carre.
	int k, ix, iy;  // parcours des coins.
	CDIllusionBlackHole *pPoint;  // point de la grille correspondant au coin courant.
	for (j = 0; j < SPIRAL_NB_PTS-1; j ++)
	{
		for (i = 0; i < SPIRAL_NB_PTS-1; i ++)
		{
			//g_print (" %d) %d;%d\n", n, i, j);
			for (k = 0; k < 4; k ++)
			{
				ix = ((k+1)&2)/2;  // 0,1,1,0
				iy = (k&2)/2;  // 0,0,1,1
				
				//g_print ("   %d) %d;%d\n", k, ix, iy);
				pPoint = &pData->pBlackHolePoints[(j+iy) * SPIRAL_NB_PTS + (i+ix)];
				//g_print ("   -> point %d/%d, coord %d/%d\n", (j+iy) * SPIRAL_NB_PTS + (i+ix), SPIRAL_NB_PTS * SPIRAL_NB_PTS, 2*(4*n+k)+1, 8 * (SPIRAL_NB_PTS - 1) * (SPIRAL_NB_PTS - 1));
				pData->pBlackHoleCoords[2*(4*n+k)] = pPoint->u;
				pData->pBlackHoleCoords[2*(4*n+k)+1] = pPoint->v;
				
				pData->pBlackHoleVertices[2*(4*n+k)] = pPoint->x;
				pData->pBlackHoleVertices[2*(4*n+k)+1] = pPoint->y;
			}
			
			n ++;
		}
	}
	//g_print ("done.\n");
}

gboolean cd_illusion_init_black_hole (Icon *pIcon, CairoDock *pDock, CDIllusionData *pData)
{
	pData->pBlackHolePoints = g_new0 (CDIllusionBlackHole, SPIRAL_NB_PTS * SPIRAL_NB_PTS);
	pData->pBlackHoleCoords = g_new0 (GLfloat, 8 * (SPIRAL_NB_PTS - 1) * (SPIRAL_NB_PTS - 1));
	pData->pBlackHoleVertices = g_new0 (GLfloat, 8 * (SPIRAL_NB_PTS - 1) * (SPIRAL_NB_PTS - 1));
	
	int i, j, n=0;
	double u, v, x, y;
	CDIllusionBlackHole *pPoint;
	for (j = 0; j < SPIRAL_NB_PTS; j ++)  // bas -> haut.
	{
		v = (double) j / SPIRAL_NB_PTS;
		y = v - .5;
		for (i = 0; i < SPIRAL_NB_PTS; i ++)  // gauche -> droite.
		{
			u = (double) i / SPIRAL_NB_PTS;
			x = u - .5;
			
			pPoint = &pData->pBlackHolePoints[n];  // n = j*N+i
			pPoint->u = u;
			pPoint->v = v;
			pPoint->fTheta0 = atan2 (y, x);
			pPoint->r0 = sqrt (x*x + y*y);
			
			n ++;
		}
	}
	
	_calculate_grid (pData);
	
	_update_coords (pData);
	
	return TRUE;
}
*/

gboolean cd_illusion_init_black_hole (Icon *pIcon, CairoDock *pDock, CDIllusionData *pData)
{
	return TRUE;
}



static GLuint s_program = 0; // compiled program to use for rendering
static GLuint s_pts = 0; // vertex buffer (uploaded only once)
static GLuint s_pts_loc = 0; // attrib location for the above
static GLuint s_tr = 0; // 2D transform (icon location and size)
static GLuint s_tex = 0; // texture location
static GLuint s_aa = 0; // alpha uniform
static GLuint s_t = 0; // current time
static GLuint s_T = 0; // total time
static GLuint s_a = 0; // attraction parameter
static GLuint s_omega = 0; // rotation speed

void cd_illusion_prepare_black_hole (void)
{
	if (!g_bUseOpenGL) return;
	
	cd_return_if_fail (s_program == 0);
	
	cd_return_if_fail (gldi_gl_offscreen_context_make_current ());
	
	s_program = gldi_gl_create_program_from_files (NULL, MY_APPLET_SHARE_DATA_DIR"/blackhole_frag.glsl");
	if (!s_program) return; // warning already shown
	
	s_pts_loc = glGetAttribLocation (s_program, "position");
	s_tr = glGetUniformLocation (s_program, "tr");
	s_tex = glGetUniformLocation (s_program, "tex");
	s_aa = glGetUniformLocation (s_program, "aa");
	s_t = glGetUniformLocation (s_program, "t");
	s_T = glGetUniformLocation (s_program, "T");
	s_a = glGetUniformLocation (s_program, "a");
	s_omega = glGetUniformLocation (s_program, "omega");
	
	GLfloat vert[] =  {1.f,  1.f, 1.f, -1.f, -1.f, -1.f, -1.f,  1.f};
	glGenBuffers (1, &s_pts);
	glBindBuffer (GL_ARRAY_BUFFER, s_pts);
	glBufferData (GL_ARRAY_BUFFER, sizeof (vert), vert, GL_STATIC_DRAW);
	glBindBuffer (GL_ARRAY_BUFFER, 0);
}


void cd_illusion_update_black_hole (Icon *pIcon, CairoDock *pDock, CDIllusionData *pData)
{
/*	_calculate_grid (pData);
	
	_update_coords (pData); */
	
	cairo_dock_redraw_container (CAIRO_CONTAINER (pDock));
}

//static float fCapsuleObjectPlaneS[4] = { 0.5f, 0., 0., 0. }; // pour un plaquages propre des textures
//static float fCapsuleObjectPlaneT[4] = { 0., 0.5f, 0., 0. };  // le 2 c'est le 'c'.
void cd_illusion_draw_black_hole_icon (Icon *pIcon, CairoDock *pDock, CDIllusionData *pData, CairoIconRenderParams *pars)
{
	if (!s_program) return;
		
	glUseProgram (s_program);
	
	glUniform1f (s_aa, pIcon->fAlpha);
	glUniform1i (s_tex, 0);
	gldi_gl_apply_icon_transform (pars, TRUE, TRUE, s_tr);
	
	float t = pData->fTime;
	float T = myConfig.iBlackHoleDuration;
	float a = myConfig.iAttraction;
	float o = 2*G_PI*myConfig.fBlackHoleRotationSpeed;
	glUniform1f (s_t, t);
	glUniform1f (s_T, T);
	glUniform1f (s_a, a);
	glUniform1f (s_omega, o);
	
	glActiveTexture (GL_TEXTURE0);
	glBindTexture (GL_TEXTURE_2D, pIcon->image.iTexture);
	glEnable (GL_BLEND);
	glBlendFunc (GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
	
	glBindBuffer (GL_ARRAY_BUFFER, s_pts);
	glEnableVertexAttribArray (s_pts_loc);
	glVertexAttribPointer (s_pts_loc, 2, GL_FLOAT, GL_FALSE, 0, 0);

	glDrawArrays (GL_TRIANGLE_FAN, 0, 4);

	glDisableVertexAttribArray (s_pts_loc);
	glBindBuffer (GL_ARRAY_BUFFER, 0);
	glUseProgram (0);
}
