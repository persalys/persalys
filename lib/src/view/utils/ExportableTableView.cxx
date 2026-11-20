//                                               -*- C++ -*-
/**
 *  @brief Exportable QTableView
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
#include "persalys/ExportableTableView.hxx"

#include "persalys/SampleTableModel.hxx"
#include "persalys/CustomStandardItemModel.hxx"
#include "persalys/QtTools.hxx"
#include "persalys/FileTools.hxx"

#include <QMenu>
#include <QMessageBox>
#include <QSortFilterProxyModel>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>

namespace PERSALYS
{

ExportableTableView::ExportableTableView(QWidget* parent)
  : CopyableTableView(parent)
{
  // default action
  exportAction_ = new QAction(QIcon(":/images/document-export-table.png"), tr("Export"), this);
  exportAction_->setStatusTip(tr("Export the data"));
  connect(exportAction_, &QAction::triggered, this, &ExportableTableView::exportData);

  setContextMenuPolicy(Qt::CustomContextMenu);
  connect(this, &ExportableTableView::customContextMenuRequested, this, &ExportableTableView::contextMenu);
}


void ExportableTableView::setExportableAsImage(const bool exportable)
{
  if (exportable)
  {
    exportableAsImageAction_ = new QAction(QIcon(":/images/document-export-table.png"), tr("Export as Image"), this);
    exportableAsImageAction_->setStatusTip(tr("Export table as image"));
    connect(exportableAsImageAction_, &QAction::triggered, this, &ExportableTableView::exportImage);
  }
}


// show the context menu when right clicking
void ExportableTableView::contextMenu(const QPoint & pos)
{
  QMenu * contextMenu(new QMenu(this));
  contextMenu->addAction(exportAction_);
  if (exportableAsImageAction_)
    contextMenu->addAction(exportableAsImageAction_);
  contextMenu->popup(this->mapToGlobal(pos));
}

void ExportableTableView::mousePressEvent(QMouseEvent *e)
{
  if(e->button() == Qt::RightButton)
  {
    return;
  }
  else
  {
    QTableView::mousePressEvent(e);
  }
}

void ExportableTableView::exportData()
{
  OT::Sample sample;
  QString text;

  if (dynamic_cast<SampleTableModel*>(model()))
  {
    sample = dynamic_cast<SampleTableModel*>(model())->getSample();
  }
  else if (dynamic_cast<QSortFilterProxyModel*>(model()))
  {
    QAbstractItemModel * sourceModel = dynamic_cast<QSortFilterProxyModel*>(model())->sourceModel();
    if (dynamic_cast<SampleTableModel*>(sourceModel))
      sample = dynamic_cast<SampleTableModel*>(sourceModel)->getSample();
  }
  else if (dynamic_cast<CustomStandardItemModel*>(model()))
  {
    text = dynamic_cast<CustomStandardItemModel*>(model())->getFormattedText();
  }

  if (sample.getSize())
  {
    if(selectionModel()->hasSelection())
    {
      OT::Sample new_sample(0, sample.getDimension());
      QList<int> rows;
      new_sample.setDescription(sample.getDescription());
      if(dynamic_cast<SampleTableModel*>(model()))
      {
        foreach( const QModelIndex & index, selectionModel()->selectedRows() )
          new_sample.add(sample[index.row()]);
      }
      else if (dynamic_cast<QSortFilterProxyModel*>(model()))
      {
        const QSortFilterProxyModel* myProxy = dynamic_cast<QSortFilterProxyModel*>(model());
        QModelIndexList indexes = myProxy->mapSelectionToSource(selectionModel()->selection()).indexes();
        QModelIndex previous = indexes.first();
        indexes.removeFirst();
        new_sample.add(sample[previous.row()]);
        foreach( const QModelIndex & index, indexes)
        {
          if(index.row() != previous.row())
            new_sample.add(sample[index.row()]);
          previous = index;
        }
      }
      sample = new_sample;
    }
    FileTools::ExportData(sample, this);
  }
  else if (!text.isEmpty())
    FileTools::ExportData(text, this);
  else
    QMessageBox::warning(this, tr("Export"), tr("The table must not be empty."));
}

void ExportableTableView::exportImage()
{
  const QMargins margins(contentsMargins());

  const int contentWidth = horizontalHeader()->length()
                           + (verticalHeader()->isVisible() ? verticalHeader()->width() : 0)
                           + 2 * frameWidth();
  const int contentHeight = verticalHeader()->length()
                            + (horizontalHeader()->isVisible() ? horizontalHeader()->height() : 0)
                            + 2 * frameWidth();

  // offscreen view to render the full table
  QTableView offscreen;
  offscreen.setModel(model());
  offscreen.setItemDelegate(itemDelegate());
  offscreen.setAlternatingRowColors(alternatingRowColors());
  offscreen.setShowGrid(showGrid());
  offscreen.setWordWrap(wordWrap());
  offscreen.setFont(font());
  offscreen.setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  offscreen.setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  offscreen.horizontalHeader()->setVisible(horizontalHeader()->isVisible());
  offscreen.verticalHeader()->setVisible(verticalHeader()->isVisible());

  // reproduce current sizes
  const int cols = model() ? model()->columnCount() : 0;
  const int rows = model() ? model()->rowCount() : 0;
  for (int c = 0; c < cols; ++c)
    offscreen.setColumnWidth(c, columnWidth(c));
  for (int r = 0; r < rows; ++r)
    offscreen.setRowHeight(r, rowHeight(r));

  // set sufficient render size
  offscreen.resize(contentWidth, contentHeight);
  offscreen.setFixedSize(contentWidth, contentHeight);
  offscreen.updateGeometry();
  offscreen.doItemsLayout();

  // image render
  const int imgW = contentWidth + margins.left() + margins.right();
  const int imgH = contentHeight + margins.top() + margins.bottom();
  QImage image(QSize(imgW, imgH), QImage::Format_ARGB32_Premultiplied);
  image.fill(palette().base().color());
  QPainter painter(&image);
  painter.translate(margins.left(), margins.top());
  offscreen.render(&painter);

  FileTools::ExportImage(image, this);
}


QWidget * ExportableTableView::GetSampleTableViewWidget(Item* item, const OT::Sample& sample)
{
  // create the Table
  ExportableTableView * tableView = new ExportableTableView;
  connect(item, &Item::dataExportRequested, tableView, &ExportableTableView::exportData);
  tableView->setSortingEnabled(true);

  SampleTableModel * tableModel = new SampleTableModel(sample, tableView);
  QSortFilterProxyModel * proxyModel = new QSortFilterProxyModel(tableView);
  proxyModel->setSourceModel(tableModel);
  proxyModel->setSortRole(Qt::UserRole);

  tableView->setModel(proxyModel);
  tableView->sortByColumn(0, Qt::AscendingOrder);
  tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);

  // create the Widget
  QWidget * mainWidget = new QWidget;
  QVBoxLayout * mainLayout = new QVBoxLayout(mainWidget);

  QHBoxLayout * hLayout = new QHBoxLayout;

  // - sample size
  QLabel * sizeLabel = new QLabel(tr("Size") + " : " + QString::number(sample.getSize()));
  hLayout->addWidget(sizeLabel);
  hLayout->addStretch();

  // - export button
  QPushButton * exportButton = new QPushButton(QIcon(":/images/document-export-table.png"), tr("Export"));
  hLayout->addWidget(exportButton);
  connect(exportButton, &QPushButton::clicked, tableView, &ExportableTableView::exportData);

  mainLayout->addLayout(hLayout);

  // - table
  mainLayout->addWidget(tableView);

  return mainWidget;
}
}
