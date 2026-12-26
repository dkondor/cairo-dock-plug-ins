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
#include "applet-notifications.h"
#include "applet-wave.h"

/*
static inline void _init_wave (GLfloat *pVertices, GLfloat *pCoords)
{
	// point bas gauche.
	pVertices[0] = -.5;
	pVertices[1] = -.5;
	pCoords[0] = 0.;
	pCoords[1] = 1.;
	
	// point bas droit.
	pVertices[2] = .5;
	pVertices[3] = -.5;
	pCoords[2] = 1.;
	pCoords[3] = 1.;
	
	// point haut gauche.
	pVertices[4] = -.5;
	pVertices[5] = .5;
	pCoords[4] = 0.;
	pCoords[5] = 0.;
	
	// point haut droit.
	pVertices[6] = .5;
	pVertices[7] = .5;
	pCoords[6] = 1;
	pCoords[7] = 0.;
}
*/
static void init (Icon *pIcon, CairoDock *pDock, CDAnimationData *pData, double dt, gboolean bUseOpenGL)
{
	if (!bUseOpenGL)  // no cairo rendering (yet).
		return;

	// pData->iNumActiveNodes = 4;
	pData->fWavePosition = - myConfig.fWaveWidth / 2 - .05;
}


static gboolean update (Icon *pIcon, CairoDock *pDock, CDAnimationData *pData, double dt, gboolean bUseOpenGL, gboolean bRepeat)
{
	if (!bUseOpenGL)  // no cairo rendering (yet).
		return FALSE;
	
	pData->fWavePosition += dt / myConfig.iWaveDuration;
	
	cairo_dock_redraw_container (CAIRO_CONTAINER (pDock));
	
	gboolean bContinue = (pData->fWavePosition - myConfig.fWaveWidth/2 < 1);
	if (! bContinue && bRepeat)
	{
		pData->fWavePosition = - myConfig.fWaveWidth / 2 - .05;
		bContinue = TRUE;
	}
	return bContinue;
}


static GLuint s_program = 0;
static GLuint s_grid_pts = 0; // vertex buffer (uploaded only once)
static GLuint s_grid_pts_loc = 0; // attrib location for the above
static GLuint s_tr = 0; // 2D transform (icon location and size)
static GLuint s_tex = 0; // texture location
static GLuint s_aa = 0; // alpha uniform
static GLuint s_wave_pos = 0;
static GLuint s_wave_ampl = 0;
static GLuint s_wave_width = 0;

static void prepare_wave (void)
{
	if (!g_bUseOpenGL) return;
	
	cd_return_if_fail (s_program == 0);
	
	cd_return_if_fail (gldi_gl_offscreen_context_make_current ());
	
	s_program = gldi_gl_create_program_from_files (MY_APPLET_SHARE_DATA_DIR"/wave_vert.glsl", MY_APPLET_SHARE_DATA_DIR"/wave_frag.glsl");
	if (!s_program) return; // warning already shown
	
	s_grid_pts_loc = glGetAttribLocation (s_program, "position");
	s_tr = glGetUniformLocation (s_program, "tr");
	s_tex = glGetUniformLocation (s_program, "tex");
	s_aa = glGetUniformLocation (s_program, "aa");
	s_wave_pos = glGetUniformLocation (s_program, "wave_pos");
	s_wave_ampl = glGetUniformLocation (s_program, "wave_ampl");
	s_wave_width = glGetUniformLocation (s_program, "wave_width");
	
	const GLfloat vertex_coords[] = {
		 1.f,  1.f,
		 1.f, -1.f,
		-1.f, -1.f,
		-1.f,  1.f,
	};
	
	glGenBuffers (1, &s_grid_pts);
	glBindBuffer (GL_ARRAY_BUFFER, s_grid_pts);
	glBufferData (GL_ARRAY_BUFFER, sizeof (vertex_coords), vertex_coords, GL_STATIC_DRAW);
	glBindBuffer (GL_ARRAY_BUFFER, 0);
}

static void free_wave_data (void)
{
	if (!g_bUseOpenGL) return;
	cd_return_if_fail (s_program != 0);
	cd_return_if_fail (gldi_gl_offscreen_context_make_current ());
	
	glDeleteProgram (s_program);
	glDeleteBuffers (1, &s_grid_pts);
	s_program = 0;
}

static void render (Icon *pIcon, CairoDock *pDock, CDAnimationData *pData, CairoIconRenderParams *pars, cairo_t *pCairoContext)
{
	if (pCairoContext != NULL)  // no cairo rendering (yet).
		return;

	glUseProgram (s_program);
	
	double sx = pars->sx;
	pars->sx *= (1.0 + 2.0 * myConfig.fWaveAmplitude);
	gldi_gl_apply_icon_transform (pars, FALSE, TRUE, s_tr);
	pars->sx = sx;
	
	glUniform1f (s_aa, pIcon->fAlpha);
	glUniform1i (s_tex, 0);
	glUniform1f (s_wave_pos, pData->fWavePosition);
	glUniform1f (s_wave_ampl, 2.0 * myConfig.fWaveAmplitude);
	glUniform1f (s_wave_width, myConfig.fWaveWidth);
	
	glActiveTexture (GL_TEXTURE0);
	glBindTexture (GL_TEXTURE_2D, pIcon->image.iTexture);
	glEnable (GL_BLEND);
	glBlendFunc (GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
	
	glBindBuffer (GL_ARRAY_BUFFER, s_grid_pts);
	glEnableVertexAttribArray (s_grid_pts_loc);
	glVertexAttribPointer (s_grid_pts_loc, 2, GL_FLOAT, GL_FALSE, 0, 0);

	glDrawArrays (GL_TRIANGLE_FAN, 0, 4);

	glDisableVertexAttribArray (s_grid_pts_loc);
	glBindBuffer (GL_ARRAY_BUFFER, 0);
	glUseProgram (0);
	
	//!! TODO: reflection !!
}

void cd_animations_register_wave (void)
{
	prepare_wave ();
	
	CDAnimation *pAnimation = &myData.pAnimations[CD_ANIMATIONS_WAVE];
	pAnimation->cName = "wave";
	pAnimation->cDisplayedName = D_("Wave");
	pAnimation->id = CD_ANIMATIONS_WAVE;
	pAnimation->bDrawIcon = TRUE;
	pAnimation->bDrawReflect = FALSE;
	pAnimation->init = init;
	pAnimation->update = update;
	pAnimation->render = render;
	pAnimation->post_render = NULL;
	pAnimation->free_data = free_wave_data;
	cd_animations_register_animation (pAnimation);
}
