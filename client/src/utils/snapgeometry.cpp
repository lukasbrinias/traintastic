/**
 * client/src/utils/snapgeometry.cpp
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

#include "snapgeometry.hpp"
#include <cstdlib>
#include <optional>

namespace {

// Edges are given as exclusive coordinates: a window at x 10, 100 wide, has
// its left edge at 10 and its right edge at 110, so two windows touch when one
// window's right edge equals the other's left edge.

struct Edges
{
  QVector<int> vertical; // x coordinates
  QVector<int> horizontal; // y coordinates
};

Edges collectEdges(const QRect& area, const QVector<QRect>& others)
{
  Edges edges;
  edges.vertical << area.x() << area.x() + area.width();
  edges.horizontal << area.y() << area.y() + area.height();
  for(const auto& r : others)
  {
    edges.vertical << r.x() << r.x() + r.width();
    edges.horizontal << r.y() << r.y() + r.height();
  }
  return edges;
}

//! Offset from \p value to the nearest candidate within \p threshold, none if out of reach
std::optional<int> snapOffset(int value, const QVector<int>& candidates, int threshold)
{
  std::optional<int> best;
  for(int c : candidates)
  {
    const int d = c - value;
    if(std::abs(d) <= threshold && (!best || std::abs(d) < std::abs(*best)))
    {
      best = d;
    }
  }
  return best;
}

//! The offset with the smaller distance, 0 if neither edge is in reach
int nearer(std::optional<int> a, std::optional<int> b)
{
  if(a && b)
  {
    return std::abs(*a) <= std::abs(*b) ? *a : *b;
  }
  return a.value_or(b.value_or(0));
}

}

QRect snapGeometry(const QRect& before, const QRect& after, const QRect& area, const QVector<QRect>& others, int threshold)
{
  const Edges edges = collectEdges(area, others);

  int left = after.x();
  int top = after.y();
  int right = after.x() + after.width();
  int bottom = after.y() + after.height();

  if(after.size() == before.size()) // move
  {
    const int dx = nearer(snapOffset(left, edges.vertical, threshold), snapOffset(right, edges.vertical, threshold));
    const int dy = nearer(snapOffset(top, edges.horizontal, threshold), snapOffset(bottom, edges.horizontal, threshold));
    return after.translated(dx, dy);
  }

  // resize: snap only the edges that changed
  if(left != before.x())
  {
    left += snapOffset(left, edges.vertical, threshold).value_or(0);
  }
  if(top != before.y())
  {
    top += snapOffset(top, edges.horizontal, threshold).value_or(0);
  }
  if(right != before.x() + before.width())
  {
    right += snapOffset(right, edges.vertical, threshold).value_or(0);
  }
  if(bottom != before.y() + before.height())
  {
    bottom += snapOffset(bottom, edges.horizontal, threshold).value_or(0);
  }
  return QRect(left, top, right - left, bottom - top);
}
