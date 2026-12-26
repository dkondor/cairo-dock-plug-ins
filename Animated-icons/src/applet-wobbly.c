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
#include "applet-wobbly.h"

#define l0 .33

static void init (Icon *pIcon, CairoDock *pDock, CDAnimationData *pData, double dt, gboolean bUseOpenGL)
{
	if (bUseOpenGL)
	{
		double x, y, cx, cy;
		int i,j;
		for (i=0; i<4; i++)
		{
			x = (i-1.5)/3;  // -.5 -> .5
			cx = 1 + fabs (x);  // 1.5 -> 1
			for (j=0; j<4; j++)
			{
				y = - (j-1.5)/3;  // -.5 -> .5
				cy = 1 + fabs (y);  // 1.5 -> 1
				switch (myConfig.iInitialStrecth)
				{
					case CD_HORIZONTAL_STRECTH :
						pData->gridNodes[i][j].x = x * cx * cy;
						pData->gridNodes[i][j].y = y * cy;
					break ;
					
					case CD_VERTICAL_STRECTH :
						pData->gridNodes[i][j].x = x * cx;
						pData->gridNodes[i][j].y = y * cy * cx;
					break ;
					
					case CD_CORNER_STRECTH :
						pData->gridNodes[i][j].x = x * cx * cy/sqrt(2);
						pData->gridNodes[i][j].y = y * cy * cx/sqrt(2);
					break ;
					case CD_ANIMATIONS_NB_STRECTH :
					break ;
				}
				
				pData->gridNodes[i][j].vx = 0.;
				pData->gridNodes[i][j].vy = 0.;
			}
		}
	}
	else
	{
		pData->iWobblyCount = 20-1;
		if (pData->fWobblyWidthFactor == 0)
			pData->fWobblyWidthFactor = 1.;
		if (pData->fWobblyHeightFactor == 0)
			pData->fWobblyHeightFactor = 1.;
	}
}

/*
#define _pulled_by2(i,j,s)\
	pNode2 = &pData->gridNodes[i][j];\
	dx = pNode2->x + pNode2->rk[s][2] - (pNode->x + pNode->rk[s][2]);\
	dy = pNode2->y + pNode2->rk[s][3] - (pNode->y + pNode->rk[s][3]);\
	l = sqrt (dx*dx + dy*dy);\
	if (0 && l > 1.5*l0) {\
	dx /= l/(l0/2/sqrt(2));\
	dy /= l/(l0/2/sqrt(2));\
	l = 1.5*l0;}\
	pNode->fx += k * dx * (1. - l0 / l);\
	pNode->fy += k * dy * (1. - l0 / l);\
	if (!bContinue && fabs (l - l0) > .005) bContinue = TRUE;
*/
#define _pulled_by(i,j)\
	pNode2 = &pData->gridNodes[i][j];\
	dx = pNode2->x - pNode->x;\
	dy = pNode2->y - pNode->y;\
	l = sqrt (dx*dx + dy*dy);\
	if (0 && l > 1.5*l0) {\
	dx /= l/(l0/2/sqrt(2));\
	dy /= l/(l0/2/sqrt(2));\
	l = 1.5*l0;}\
	pNode->fx += k * dx * (1. - l0 / l);\
	pNode->fy += k * dy * (1. - l0 / l);\
	if (!bContinue && fabs (l - l0) > .005) bContinue = TRUE;

/*y' = f(t, y),
=> y_{n+1} = y_n + {h / 6} (k_1 + 2k_2 + 2k_3 + k_4)
    k_1 = f ( t_n, y_n )
    k_2 = f ( t_n + {h / 2}, y_n + {h / 2} k_1 )
    k_3 = f ( t_n + {h / 2}, y_n + {h / 2} k_2 )
    k_4 = f ( t_n + h, y_n + h k_3)
Ici : X' = f(Xn), avec X = {vx, vy, x, y} et f = {sum(Fx), sum(Fy), d/dt, d/dt}*/
/*
static inline gboolean _calculate_forces (CDAnimationGridNode *pNode, int step, CDAnimationData *pData)
{
	double k = myConfig.fSpringConstant;
	double f = myConfig.fFriction;
	gboolean bContinue = FALSE;
	CDAnimationGridNode *pNode2;
	double dx, dy, l;
	int i,j;
	for (i=0; i<4; i++)
	{
		for (j=0; j<4; j++)
		{
			pNode->fx = 0.;
			pNode->fy = 0.;
			
			if (i > 0)
			{
				_pulled_by2 (i-1, j, step);
			}
			if (i < 3)
			{
				_pulled_by2 (i+1, j, step);
			}
			if (j > 0)
			{
				_pulled_by2 (i, j-1, step);
			}
			if (j < 3)
			{
				_pulled_by2 (i, j+1, step);
			}
			
			pNode->fx -= f * (pNode->vx + pNode->rk[step][0]);
			pNode->fy -= f * (pNode->vy + pNode->rk[step][1]);
		}
	}
	return bContinue;
}

#define _sum_rk(i) (2*pNode->rk[1][i] + 4*pNode->rk[2][i] + 2*pNode->rk[3][i] + pNode->rk[4][i]) / 6.

gboolean cd_animations_update_wobbly2 (CairoDock *pDock, CDAnimationData *pData, double dt, gboolean bWillContinue)
{
	CDAnimationGridNode *pNode;
	gboolean bContinue = FALSE;
	
	int i,j;
	// k_1 = f ( t_n, y_n ) = f(Xn)
	for (i=0; i<4; i++)
	{
		for (j=0; j<4; j++)
		{
			pNode = &pData->gridNodes[i][j];
			
			bContinue |= _calculate_forces (pNode, 0, pData);
			pNode->rk[1][0] = pNode->fx * dt/2;
			pNode->rk[1][1] = pNode->fy * dt/2;
			pNode->rk[1][2] = pNode->vx * dt/2;
			pNode->rk[1][3] = pNode->vy * dt/2;
		}
	}
	// k_2 = f ( t_n + {h / 2}, y_n + {h / 2} k_1 ) = f(Xn + dt/2*k_1)
	for (i=0; i<4; i++)
	{
		for (j=0; j<4; j++)
		{
			pNode = &pData->gridNodes[i][j];
			_calculate_forces (pNode, 1, pData);
			pNode->rk[2][0] = pNode->fx * dt/2;
			pNode->rk[2][1] = pNode->fy * dt/2;
			pNode->rk[2][2] = pNode->vx * dt/2;
			pNode->rk[2][3] = pNode->vy * dt/2;
		}
	}
	// k_3 = f ( t_n + {h / 2}, y_n + {h / 2} k_2 ) = f(Xn + dt/2*k_2)
	for (i=0; i<4; i++)
	{
		for (j=0; j<4; j++)
		{
			pNode = &pData->gridNodes[i][j];
			_calculate_forces (pNode, 2, pData);
			pNode->rk[3][0] = pNode->fx * dt;
			pNode->rk[3][1] = pNode->fy * dt;
			pNode->rk[3][2] = pNode->vx * dt;
			pNode->rk[3][3] = pNode->vy * dt;
		}
	}
	// k_4 = f ( t_n + h, y_n + h k_3) = f(Xn + dt*k_3)
	for (i=0; i<4; i++)
	{
		for (j=0; j<4; j++)
		{
			pNode = &pData->gridNodes[i][j];
			_calculate_forces (pNode, 3, pData);
			pNode->rk[4][0] = pNode->fx * dt;
			pNode->rk[4][1] = pNode->fy * dt;
			pNode->rk[4][2] = pNode->vx * dt;
			pNode->rk[4][3] = pNode->vy * dt;
		}
	}
	// y_{n+1} = y_n + {h / 6} (k_1 + 2k_2 + 2k_3 + k_4)
	for (i=0; i<4; i++)
	{
		for (j=0; j<4; j++)
		{
			pNode = &pData->gridNodes[i][j];
			pNode->vx = _sum_rk (0);
			pNode->vy = _sum_rk (1);
			pNode->x = _sum_rk (2);
			pNode->y = _sum_rk (3);
		}
	}
	
	for (i=0; i<4; i++)
	{
		for (j=0; j<4; j++)
		{
			pNode = &pData->gridNodes[i][j];
			pData->pCtrlPts[j][i][0] = pNode->x;
			pData->pCtrlPts[j][i][1] = pNode->y;
		}
	}
	
	cairo_dock_redraw_container (CAIRO_CONTAINER (pDock));
	return bContinue;
}
*/

static gboolean update (Icon *pIcon, CairoDock *pDock, CDAnimationData *pData, double dt, gboolean bUseOpenGL, gboolean bRepeat)
{
	gboolean bContinue = FALSE;
	if (bUseOpenGL)
	{
		const int n = 10;
		double k = myConfig.fSpringConstant;
		double f = myConfig.fFriction;
		dt /= 1e3 * n;
		CDAnimationGridNode *pNode, *pNode2;
		
		double dx, dy, l;
		int i,j,m;
		for (m=0; m<n; m++)
		{
			for (i=0; i<4; i++)
			{
				for (j=0; j<4; j++)
				{
					pNode = &pData->gridNodes[i][j];
					pNode->fx = 0.;
					pNode->fy = 0.;
					
					if (i > 0)
					{
						_pulled_by (i-1, j);
					}
					if (i < 3)
					{
						_pulled_by (i+1, j);
					}
					if (j > 0)
					{
						_pulled_by (i, j-1);
					}
					if (j < 3)
					{
						_pulled_by (i, j+1);
					}
				}
			}
			
			double _vx, _vy;
			for (i=0; i<4; i++)
			{
				for (j=0; j<4; j++)
				{
					pNode = &pData->gridNodes[i][j];
					pNode->fx -= f * pNode->vx;
					pNode->fy -= f * pNode->vy;
					
					_vx = pNode->vx;
					_vy = pNode->vy;
					pNode->vx += pNode->fx * dt;  // Runge-Kutta d'ordre 1.
					pNode->vy += pNode->fy * dt;
					
					pNode->x += (pNode->vx + _vx)/2 * dt;
					pNode->y += (pNode->vy + _vy)/2 * dt;
				}
			}
		}
		
		for (i=0; i<4; i++)
		{
			for (j=0; j<4; j++)
			{
				pNode = &pData->gridNodes[i][j];
				pData->pCtrlPts[j][i][0] = pNode->x;
				pData->pCtrlPts[j][i][1] = pNode->y;
			}
		}
		
		cairo_dock_redraw_container (CAIRO_CONTAINER (pDock));
	}
	else
	{
		int iNbIterInOneRound = 20;
		int c = pData->iWobblyCount;
		int n = iNbIterInOneRound / 4;  // nbre d'iteration pour 1 etirement/retrecissement.
		int k = c%n;
		
		double fDamageWidthFactor = (c == iNbIterInOneRound-1 ? 1. : pData->fWobblyWidthFactor);
		double fDamageHeightFactor = (c == iNbIterInOneRound-1 ? 1. : pData->fWobblyHeightFactor);
		double fMinSize = .3, fMaxSize = MIN (1.75, pDock->container.iHeight / pIcon->fWidth);  // au plus 1.75, soit 3/8 de l'icone qui deborde de part et d'autre de son emplacement. c'est suffisamment faible pour ne pas trop empieter sur ses voisines.
		
		double fSizeFactor = ((c/n) & 1 ? 1. / (n - k) : 1. / (1 + k));
		//double fSizeFactor = ((c/n) & 1 ? 1.*(k+1)/n : 1.*(n-k)/n);
		fSizeFactor = (fMinSize - fMaxSize) * fSizeFactor + fMaxSize;
		
		if ((c/(2*n)) & 1)
		{
			pData->fWobblyWidthFactor = fSizeFactor;
			pData->fWobblyHeightFactor = fMinSize;
			//g_print ("%d) width <- %.2f ; height <- %.2f (%d)\n", c, pData->fWidthFactor, pData->fHeightFactor, k);
		}
		else if (c != 0 || bRepeat)
		{
			pData->fWobblyHeightFactor = fSizeFactor;
			pData->fWobblyWidthFactor = fMinSize;
			//g_print ("%d) height <- %.2f ; width <- %.2f (%d)\n", c, pData->fHeightFactor, pData->fWidthFactor, k);
		}
		else
		{
			pData->fWobblyHeightFactor = 1.;
			pData->fWobblyWidthFactor = 1.;
		}
		pData->iWobblyCount --;
		
		if (! pDock->bIsShrinkingDown && ! pDock->bIsGrowingUp)
		{
			fDamageWidthFactor = MAX (fDamageWidthFactor, pData->fWobblyWidthFactor);
			fDamageHeightFactor = MAX (fDamageHeightFactor, pData->fWobblyHeightFactor);
			pIcon->fWidthFactor *= fDamageWidthFactor;
			pIcon->fHeightFactor *= fDamageHeightFactor;
			
			cairo_dock_redraw_icon (pIcon);
			
			pIcon->fWidthFactor /= fDamageWidthFactor;
			pIcon->fHeightFactor /= fDamageHeightFactor;
		}
		bContinue = (pData->iWobblyCount >= 0);
	}
	
	if (! bContinue && bRepeat)
		init (pIcon, pDock, pData, dt, bUseOpenGL);
	return bContinue;
}



static GLuint s_program = 0; // compiled program to use for rendering
static GLuint s_grid_pts = 0; // vertex buffer (uploaded only once)
static GLuint s_grid_ix = 0; // index buffer for the above
static GLuint s_grid_pts_loc = 0; // attrib location for the above
static GLsizei s_num_triangles = 0; // number of triangles in s_grid_ix
static GLuint s_ctrl_pts = 0; // control points (4x4x2 uniform)
static GLuint s_tr = 0; // 2D transform (icon location and size)
static GLuint s_tex = 0; // texture location
static GLuint s_aa = 0; // alpha uniform

static void prepare_wobbly (void)
{
	if (!g_bUseOpenGL) return;
	
	cd_return_if_fail (s_program == 0);
	
	cd_return_if_fail (gldi_gl_offscreen_context_make_current ());
	
	s_program = gldi_gl_create_program_from_files (MY_APPLET_SHARE_DATA_DIR"/wobbly_vert.glsl", NULL);
	if (!s_program) return; // warning already shown
	
	s_grid_pts_loc = glGetAttribLocation (s_program, "position");
	s_ctrl_pts = glGetUniformLocation (s_program, "ctrl_pts");
	s_tr = glGetUniformLocation (s_program, "tr");
	s_tex = glGetUniformLocation (s_program, "tex");
	s_aa = glGetUniformLocation (s_program, "aa");
	
	GLfloat *pts = g_new (GLfloat, myConfig.iNbGridNodes * myConfig.iNbGridNodes * 2);
	int i, j;
	for (i = 0; i < myConfig.iNbGridNodes; i++) for (j = 0; j < myConfig.iNbGridNodes; j++)
	{
		pts[2 * i * myConfig.iNbGridNodes + 2 * j    ] = ((double)i) / (myConfig.iNbGridNodes - 1);
		pts[2 * i * myConfig.iNbGridNodes + 2 * j + 1] = ((double)j) / (myConfig.iNbGridNodes - 1);
	}
	glGenBuffers (1, &s_grid_pts);
	glBindBuffer (GL_ARRAY_BUFFER, s_grid_pts);
	glBufferData (GL_ARRAY_BUFFER, sizeof (GLfloat) * myConfig.iNbGridNodes * myConfig.iNbGridNodes * 2, pts, GL_STATIC_DRAW);
	glBindBuffer (GL_ARRAY_BUFFER, 0);
	g_free (pts);
	
	s_num_triangles = 2 * (myConfig.iNbGridNodes - 1) * (myConfig.iNbGridNodes - 1);
	GLushort *ix = g_new (GLushort, 3 * s_num_triangles);
	for (i = 0; i < myConfig.iNbGridNodes - 1; i++) for (j = 0; j < myConfig.iNbGridNodes - 1; j++)
	{
		int base = 6 * i * (myConfig.iNbGridNodes - 1) + 6 * j;
		
		ix[base]     = i * myConfig.iNbGridNodes + j; // top left
		ix[base + 1] = i * myConfig.iNbGridNodes + j + 1; // top right
		ix[base + 2] = (i + 1) * myConfig.iNbGridNodes + j; // bottom left
		
		ix[base + 3] = (i + 1) * myConfig.iNbGridNodes + j; // bottom left
		ix[base + 4] = i * myConfig.iNbGridNodes + j + 1; // top right
		ix[base + 5] = (i + 1) * myConfig.iNbGridNodes + j + 1; // bottom right
	}
	glGenBuffers (1, &s_grid_ix);
	glBindBuffer (GL_ELEMENT_ARRAY_BUFFER, s_grid_ix);
	glBufferData (GL_ELEMENT_ARRAY_BUFFER, sizeof (GLushort) * 3 * s_num_triangles, ix, GL_STATIC_DRAW);
	glBindBuffer (GL_ELEMENT_ARRAY_BUFFER, 0);
	g_free (ix);
}

static void free_wobbly_data (void)
{
	if (!g_bUseOpenGL) return;
	cd_return_if_fail (s_program != 0);
	cd_return_if_fail (gldi_gl_offscreen_context_make_current ());
	
	glDeleteProgram (s_program);
	glDeleteBuffers (1, &s_grid_pts);
	glDeleteBuffers (1, &s_grid_ix);
	s_program = 0;
}

static void render (Icon *pIcon, CairoDock *pDock, CDAnimationData *pData, CairoIconRenderParams *pars, cairo_t *pCairoContext)
{
	if (pCairoContext)
	{
		pars->sx *= pData->fWobblyWidthFactor;
		pars->sy *= pData->fWobblyHeightFactor;
		
		cairo_dock_draw_icon_cairo (pIcon, pDock, pCairoContext, pars);
		
		pars->sx /= pData->fWobblyWidthFactor;
		pars->sy /= pData->fWobblyHeightFactor;
	}
	else
	{
		if (!s_program) return;
		
		glUseProgram (s_program);
		
		glUniform1f (s_aa, pIcon->fAlpha);
		glUniform1i (s_tex, 0);
		gldi_gl_apply_icon_transform (pars, TRUE, TRUE, s_tr);
		glUniform2fv (s_ctrl_pts, 16, &pData->pCtrlPts[0][0][0]);
		
		glActiveTexture (GL_TEXTURE0);
		glBindTexture (GL_TEXTURE_2D, pIcon->image.iTexture);
		glEnable (GL_BLEND);
		glBlendFunc (GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

		glBindBuffer (GL_ARRAY_BUFFER, s_grid_pts);
		glBindBuffer (GL_ELEMENT_ARRAY_BUFFER, s_grid_ix);
		glEnableVertexAttribArray (s_grid_pts_loc);
		glVertexAttribPointer (s_grid_pts_loc, 2, GL_FLOAT, GL_FALSE, 0, 0);

		glDrawElements (GL_TRIANGLES, 3 * s_num_triangles, GL_UNSIGNED_SHORT, 0);

		glDisableVertexAttribArray (s_grid_pts_loc);
		glBindBuffer (GL_ARRAY_BUFFER, 0);
		glBindBuffer (GL_ELEMENT_ARRAY_BUFFER, 0);
		glUseProgram (0);
		
		//!! TODO: reflection !!
	}
}


void cd_animations_register_wobbly (void)
{
	prepare_wobbly ();
	
	CDAnimation *pAnimation = &myData.pAnimations[CD_ANIMATIONS_WOBBLY];
	pAnimation->cName = "wobbly";
	pAnimation->cDisplayedName = D_("Wobbly");
	pAnimation->id = CD_ANIMATIONS_WOBBLY;
	pAnimation->bDrawIcon = TRUE;
	pAnimation->bDrawReflect = FALSE;
	pAnimation->init = init;
	pAnimation->update = update;
	pAnimation->render = render;
	pAnimation->post_render = NULL;
	pAnimation->free_data = free_wobbly_data;
	cd_animations_register_animation (pAnimation);
}
