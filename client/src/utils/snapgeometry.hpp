/**
 * client/src/utils/snapgeometry.hpp
 *
 * This file is part of the traintastic source code.
 *
 * Copyright (C) 2026 Lukas Brinias
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */

#ifndef TRAINTASTIC_CLIENT_UTILS_SNAPGEOMETRY_HPP
#define TRAINTASTIC_CLIENT_UTILS_SNAPGEOMETRY_HPP

#include <QRect>
#include <QVector>

/**
 * \brief Snap a window's geometry to the edges of its area and of other windows
 *
 * A move keeps the window's size: it shifts the window by the smallest offset
 * that puts one of its edges on a nearby edge. A resize snaps only the edges
 * that changed.
 *
 * \param[in] before Geometry when the drag started
 * \param[in] after Geometry when the drag ended
 * \param[in] area Area the window lives in
 * \param[in] others Geometries of the other windows
 * \param[in] threshold Largest distance in pixels that snaps
 * \return The snapped geometry, \p after if nothing is in reach
 */
QRect snapGeometry(const QRect& before, const QRect& after, const QRect& area, const QVector<QRect>& others, int threshold);

#endif
