/**
 * client/src/mdiarea.cpp
 *
 * This file is part of the traintastic source code.
 *
 * Copyright (C) 2019-2021,2024 Reinder Feenstra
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

#include "mdiarea.hpp"
#include <QMdiSubWindow>
#include <QMouseEvent>
#include <QPushButton>
#include <QAction>
#include <QResizeEvent>
#include <QPainter>
#include <QSvgRenderer>
#include <QStylePainter>
#include <QStyleOptionButton>
#include <QStyle>
#include "utils/snapgeometry.hpp"

class BigIconPushButton : public QPushButton
{
  protected:
    void paintEvent(QPaintEvent* /*event*/) override
    {
      const int margin = height() / 8;
      const int iconHeight = 64;
      const int iconWidth = iconHeight;

      QStylePainter painter(this);
      QStyleOptionButton opt;
      initStyleOption(&opt);

      // Draw the button outline:
      opt.text.clear();
      opt.icon = QIcon();
      painter.drawControl(QStyle::CE_PushButton, opt);

      // Draw the icon:
      painter.drawPixmap((width() - iconWidth) / 2, margin, icon().pixmap(iconWidth, iconHeight));

      // Draw the text:
      QRect textRect = opt.rect;
      textRect.setBottom(textRect.bottom() - margin);
      painter.drawText(textRect, Qt::AlignHCenter | Qt::AlignBottom, text());
    }

  public:
    BigIconPushButton(const QIcon& icon, const QString& text, QWidget* parent)
      : QPushButton(icon, text, parent)
    {
      setMinimumSize(120, 120);
    }
};


MdiArea::MdiArea(QWidget* parent) :
  QMdiArea(parent),
  m_backgroundImage{new QSvgRenderer(QStringLiteral(":/backgroundimage.svg"), this)}
{
  // sub windows become children of the viewport, watch them for snapping:
  viewport()->installEventFilter(this);
}

bool MdiArea::eventFilter(QObject* watched, QEvent* event)
{
  if(watched == viewport())
  {
    if(event->type() == QEvent::ChildAdded)
    {
      // a child may still be under construction here, so don't cast it yet;
      // the filter below only acts on sub windows:
      static_cast<QChildEvent*>(event)->child()->installEventFilter(this);
    }
  }
  else if(auto* window = qobject_cast<QMdiSubWindow*>(watched))
  {
    // QMdiSubWindow moves and resizes itself on mouse events on its title bar
    // and border; snap once the mouse button is released:
    if(event->type() == QEvent::MouseButtonPress && static_cast<QMouseEvent*>(event)->button() == Qt::LeftButton)
    {
      m_dragWindow = window;
      m_dragStartGeometry = window->geometry();
    }
    else if(event->type() == QEvent::MouseButtonRelease && window == m_dragWindow)
    {
      snapSubWindow(window);
      m_dragWindow.clear();
    }
  }
  return QMdiArea::eventFilter(watched, event);
}

void MdiArea::snapSubWindow(QMdiSubWindow* window)
{
  if(window->isMaximized() || window->isMinimized() || window->geometry() == m_dragStartGeometry)
  {
    return;
  }

  QVector<QRect> others;
  for(auto* other : subWindowList())
  {
    if(other != window && other->isVisible() && !other->isMinimized() && !other->isMaximized())
    {
      others.append(other->geometry());
    }
  }

  const QRect snapped = snapGeometry(m_dragStartGeometry, window->geometry(), viewport()->rect(), others, snapThreshold);
  if(snapped != window->geometry())
  {
    window->setGeometry(snapped);
  }
}

void MdiArea::addBackgroundAction(QAction* action)
{
  QPushButton* button = new BigIconPushButton(action->icon(), action->text(), this);
  connect(button, &QPushButton::clicked, action, &QAction::trigger);
  button->show();
  m_backgroundActionButtons.emplace_back(action, button);

  updateButtonPositions();
}

void MdiArea::removeBackgroundAction(QAction* action)
{
  auto it = std::find_if(m_backgroundActionButtons.begin(), m_backgroundActionButtons.end(), [action](const auto& i) { return i.first == action; });
  if(it != m_backgroundActionButtons.end())
  {
    delete it->second;
    m_backgroundActionButtons.erase(it);
    updateButtonPositions();
  }
}

void MdiArea::paintEvent(QPaintEvent* event)
{
  QMdiArea::paintEvent(event);

  // paint Traintastic logo on background:
  const QSize sz = viewport()->size();
  const qreal n = qMax(64., qMin(sz.width(), sz.height()) / 1.5);

  QPainter painter(viewport());
  m_backgroundImage->render(&painter, QRectF((sz.width() - n) / 2, (sz.height() - n) / 2, n, n));
}

void MdiArea::resizeEvent(QResizeEvent* event)
{
  QMdiArea::resizeEvent(event);
  if(event->size().width() != event->oldSize().width())
    updateButtonPositions();
}

void MdiArea::updateButtonPositions()
{
  const int buttonMargin = 20;

  int totalWidth = -buttonMargin;
  for(const auto& it : m_backgroundActionButtons)
    totalWidth += it.second->width() + buttonMargin;

  int x = (width() - totalWidth) / 2;
  for(const auto& it : m_backgroundActionButtons)
  {
    it.second->move(x, buttonMargin);
    x += it.second->width() + buttonMargin;
  }
}
