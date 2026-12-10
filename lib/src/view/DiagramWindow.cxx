//                                               -*- C++ -*-
/**
 *  @brief SubWindow base class to define the diagram of a model
 *
 *  Copyright 2015-2026 EDF-Phimeca
 *
 *  This library is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU Lesser General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public License
 *  along with this library.  If not, see <http://www.gnu.org/licenses/>.
 *
 */
#include "persalys/DiagramWindow.hxx"

#include "persalys/Arrow.hxx"

#include <QVBoxLayout>
#include <QGraphicsView>
#include <QSplitter>
#include <QTextBrowser>
#include <QApplication>
#include <QWindow>
#include <QScreen>
#include <QMouseEvent>

using namespace OT;

namespace PERSALYS
{

DiagramWindow::DiagramWindow(Item * item, QWidget * parent)
  : SubWindow(item, parent)
{
  QVBoxLayout * mainLayout = new QVBoxLayout(this);

  titleLabel_ = new TitleLabel(tr("Study workflow"));
  mainLayout->addWidget(titleLabel_);

  // Widgets
  auto *splitter = new QSplitter(Qt::Vertical);

  graphView_ = new QGraphicsView(this);
  scene_ = new QGraphicsScene(this);
  // Full repaints
  graphView_->setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
  graphView_->setCacheMode(QGraphicsView::CacheNone);

  // -- set scene --
  graphView_->setScene(scene_);
  splitter->addWidget(graphView_);
  splitter->setStretchFactor(0, 3);

  // hover messages are handled at the scene level (no overlay widget),
  // so they keep working for disabled buttons without covering them
  graphView_->setMouseTracking(true);
  graphView_->viewport()->setMouseTracking(true);
  graphView_->viewport()->installEventFilter(this);

  // -- text area --
  textArea_ = new QTextEdit;
  textArea_->setReadOnly(true);
  splitter->addWidget(textArea_);
  splitter->setStretchFactor(1, 1);

  mainLayout->addWidget(splitter);

  // XRandR can change screen geometry without adding or removing a QScreen.
  for (QScreen * screen : qApp->screens())
    watchScreen(screen);
  connect(qApp, &QApplication::screenAdded, this, &DiagramWindow::watchScreen, Qt::UniqueConnection);
  connect(qApp, &QApplication::screenRemoved, this, &DiagramWindow::refreshDiagram, Qt::UniqueConnection);
}


void DiagramWindow::appendButton(DiagramPushButton *button, const unsigned int row, DiagramPushButton *parentButton)
{
  buttons_[button] = parentButton;
  QGraphicsProxyWidget *proxy = scene_->addWidget(button);
  proxy->setCacheMode(QGraphicsItem::NoCache);
  if (!parentButton)
    proxy->setPos(0, row);
  else
  {
    Q_ASSERT(proxies_.contains(parentButton));
    proxy->setPos(proxies_[parentButton]->pos().x() + 1, row);
    columnNumber_ = std::max(columnNumber_, (int)proxy->x());
  }
  proxies_[button] = proxy;
}


void DiagramWindow::updateDiagram()
{
  QList<DiagramPushButton *> buttons = buttons_.keys();

  int boxWidth = 0;
  int boxHeight = 0;

  for (auto const *button : buttons)
  {
    // get button max size
    boxWidth = std::max(boxWidth, button->width());
    boxHeight = std::max(boxHeight, button->height());
  }

  const int horizontalSpace = 60;
  const int verticalSpace = 20;
  const int rowPos = boxHeight + verticalSpace;
  const int columnPos = boxWidth + horizontalSpace;

  for (auto *button : buttons)
  {
    // resize button : we want that all the buttons have the same dimensions
    button->resize(boxWidth, boxHeight);

    // set button position
    const QPointF newPos(proxies_[button]->pos().x() * columnPos, proxies_[button]->pos().y() * rowPos);
    proxies_[button]->setPos(newPos);
  }

  // arrows : do it after resizing/moving buttons
  const int buttonMargin = 3;
  const QPointF hOffset(boxWidth + buttonMargin, boxHeight * 0.5);
  const QPointF vOffset(-buttonMargin, boxHeight * 0.5);

  for (auto *button : buttons)
  {
    if (proxies_[button]->pos().x() > 0)
    {
      Q_ASSERT(proxies_.contains(buttons_[button]));
      const QPointF parentPos(proxies_[buttons_[button]]->pos());
      const QPointF newPos(proxies_[button]->pos().x(), proxies_[button]->pos().y());

      auto * arrow = new Arrow(parentPos + hOffset, newPos + vOffset);

      connect(button, &DiagramPushButton::enabledChanged, arrow, &Arrow::setValidity);
      scene_->addItem(arrow);
    }
  }
}


bool DiagramWindow::eventFilter(QObject * watched, QEvent * event)
{
  if (watched != graphView_->viewport())
    return QWidget::eventFilter(watched, event);
  if (event->type() != QEvent::MouseMove && event->type() != QEvent::Leave)
    return QWidget::eventFilter(watched, event);

  DiagramPushButton * button = nullptr;
  if (event->type() == QEvent::MouseMove)
  {
    const QPoint viewportPos = static_cast<QMouseEvent*>(event)->pos();
    const QPointF scenePos = graphView_->mapToScene(viewportPos);
    for (QGraphicsItem * item = scene_->itemAt(scenePos, graphView_->transform()); item; item = item->parentItem())
    {
      if (QGraphicsProxyWidget * proxy = dynamic_cast<QGraphicsProxyWidget*>(item))
      {
        button = qobject_cast<DiagramPushButton*>(proxy->widget());
        break;
      }
    }
  }
  updateHover(button);
  return QWidget::eventFilter(watched, event);
}


void DiagramWindow::updateHover(DiagramPushButton * button)
{
  // only act on target changes: emitting cursor requests on every move
  // floods the X queue and the visible cursor lags behind the pointer
  if (button == lastHoverButton_)
    return;
  lastHoverButton_ = button;
  if (!button)
  {
    textArea_->clear();
    graphView_->viewport()->unsetCursor();
    return;
  }
  textArea_->setHtml(button->hoverMessage());
  // a placeholder is a hint, not a disabled action: keep the normal cursor
  if (!button->isPlaceholder() && !button->isEnabled())
    graphView_->viewport()->setCursor(Qt::ForbiddenCursor);
  else
    graphView_->viewport()->unsetCursor();
}


void DiagramWindow::watchScreen(QScreen * screen)
{
  connect(screen, &QScreen::geometryChanged, this, &DiagramWindow::refreshDiagram, Qt::UniqueConnection);
  connect(screen, &QScreen::availableGeometryChanged, this, &DiagramWindow::refreshDiagram, Qt::UniqueConnection);
  connect(screen, &QScreen::virtualGeometryChanged, this, &DiagramWindow::refreshDiagram, Qt::UniqueConnection);
  refreshDiagram();
}


void DiagramWindow::showEvent(QShowEvent * event)
{
  QWidget::showEvent(event);
  // windowHandle only exists once shown: hook screen switches (RDP, kscreen)
  if (windowHandle())
    connect(windowHandle(), &QWindow::screenChanged, this, &DiagramWindow::refreshDiagram, Qt::UniqueConnection);
  refreshDiagram();
}


void DiagramWindow::changeEvent(QEvent * event)
{
  QWidget::changeEvent(event);
  // repaint after lock screen / activation / palette or style changes
  if (event->type() == QEvent::ActivationChange || event->type() == QEvent::WindowStateChange
      || event->type() == QEvent::ApplicationStateChange || event->type() == QEvent::PaletteChange
      || event->type() == QEvent::StyleChange)
  {
    refreshDiagram();
  }
}


void DiagramWindow::refreshDiagram()
{
  // screen disconnect hides embedded widgets and their proxies while the
  // window stays visible: restore visibility before repainting
  for (auto *button : buttons_.keys())
  {
    if (proxies_.contains(button))
      proxies_[button]->setVisible(true);
    button->show();

    button->style()->unpolish(button);
    button->style()->polish(button);
    button->update();
    if (proxies_.contains(button))
      proxies_[button]->update();
  }
  if (scene_)
  {
    scene_->invalidate(scene_->sceneRect(), QGraphicsScene::AllLayers);
    scene_->update();
  }
  if (graphView_)
  {
    graphView_->resetCachedContent();
    if (graphView_->viewport())
      graphView_->viewport()->update();
    graphView_->update();
  }
}
}
