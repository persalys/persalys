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
#ifndef PERSALYS_DIAGRAMWINDOW_HXX
#define PERSALYS_DIAGRAMWINDOW_HXX

#include "persalys/SubWindow.hxx"
#include "persalys/Item.hxx"
#include "persalys/DiagramPushButton.hxx"

#include <QGraphicsProxyWidget>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QTextEdit>
#include <QShowEvent>

class QScreen;

namespace PERSALYS
{
class PERSALYS_VIEW_API DiagramWindow : public SubWindow
{
  Q_OBJECT

public :
  explicit DiagramWindow(Item * item, QWidget *parent = nullptr);

public slots:
  void refreshDiagram();

protected:
  void appendButton(DiagramPushButton *button, const unsigned int row, DiagramPushButton *parentButton = 0);
  void updateDiagram();
  void showEvent(QShowEvent * event) override;
  void changeEvent(QEvent * event) override;
  bool eventFilter(QObject * watched, QEvent * event) override;
  void updateHover(DiagramPushButton * button);
  void watchScreen(QScreen * screen);

  int columnNumber_ = 0;
  QGraphicsView * graphView_ = nullptr;
  QGraphicsScene * scene_ = nullptr;
  TitleLabel * titleLabel_ = nullptr;
  QMap<DiagramPushButton*, DiagramPushButton*> buttons_;
  QMap<DiagramPushButton*, QGraphicsProxyWidget*> proxies_;
  QTextEdit * textArea_ = nullptr;
  DiagramPushButton * lastHoverButton_ = nullptr;
};
}
#endif
