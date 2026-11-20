//                                               -*- C++ -*-
/**
 *  @brief QWidget for Morris analysis result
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
#include "persalys/MorrisResultWidget.hxx"

#include "persalys/MorrisPlot.hxx"
#include "persalys/QtTools.hxx"
#include "persalys/CheckableHeaderView.hxx"
#include "persalys/CopyableTableView.hxx"
#include "persalys/MorrisResultTableModel.hxx"
#include "persalys/WidgetBoundToDockWidget.hxx"
#include "persalys/GraphConfigurationWidget.hxx"

#include <QVBoxLayout>
#include <QGroupBox>
#include <QSplitter>
#include <QSortFilterProxyModel>
#include <QScrollArea>

#include <qwt_legend.h>
#include <qwt_slider.h>

#include <algorithm>

using namespace OT;

namespace PERSALYS
{

MorrisResultWidget::MorrisResultWidget(MorrisResult &result, const int outIndex, QWidget *parent)
  : QWidget(parent)
  , result_(result)
  , outputIndex_(outIndex)
  , markersMuSigma_()
  , markersMuMu_()
{
  buildInterface();
}


void MorrisResultWidget::buildInterface()
{
  // get result info
  const UnsignedInteger nbInVar = result_.getMeanElementaryEffects(outputIndex_).getSize();

  Point a = result_.getMeanAbsoluteElementaryEffects(outputIndex_);
  std::pair<Collection<Scalar>::iterator, Collection<Scalar>::iterator> p = std::minmax_element(a.begin(), a.end());
  const Scalar maxMeanStarEffect = (*p.second);

  a = result_.getMeanElementaryEffects(outputIndex_);
  p = std::minmax_element(a.begin(), a.end());
  const Scalar maxMeanEffect = (*p.second);

  a = result_.getStandardDeviationElementaryEffects(outputIndex_);
  p = std::minmax_element(a.begin(), a.end());
  const Scalar maxStdEffect = (*p.second);

  const Scalar noEffectBoundary = result_.getNoEffectBoundary(outputIndex_);

  // - var names
  const QStringList names(QtOT::DescriptionToStringList(result_.getDesignOfExperiment().getInputSample().getDescription()));

  // main layout
  QVBoxLayout * mainLayout = new QVBoxLayout(this);

  // right splitter
  QSplitter * mainSplitter = new QSplitter(Qt::Vertical);
  mainLayout->addWidget(mainSplitter);

  // first widget of mainSplitter : tabWidget
  QTabWidget * tabWidget = new QTabWidget;
  mainSplitter->addWidget(tabWidget);
  mainSplitter->setStretchFactor(0, 3);

  // tab plot (µ*, σ)
  QScrollArea * scrollArea = new QScrollArea;
  scrollArea->setWidgetResizable(true);

  MorrisPlot * plotMuStarSigma = new MorrisPlot(tr("morrisResult"), QPointF(noEffectBoundary, 0));
  connect(this, &MorrisResultWidget::plotItemsChanged, plotMuStarSigma, &MorrisPlot::replot);

  SimpleGraphSetting * graphSetting = new SimpleGraphSetting(plotMuStarSigma, this);

  scrollArea->setWidget(new WidgetBoundToDockWidget(plotMuStarSigma, graphSetting, this));
  tabWidget->addTab(scrollArea, tr("Graph (µ*, σ)"));

  // tab plot (µ*, µ)
  scrollArea = new QScrollArea;
  scrollArea->setWidgetResizable(true);

  MorrisPlot * plotMuStarMu = new MorrisPlot(tr("morrisResultMuStarMu"), QPointF(noEffectBoundary, 0));
  connect(this, &MorrisResultWidget::plotItemsChanged, plotMuStarMu, &MorrisPlot::replot);

  graphSetting = new SimpleGraphSetting(plotMuStarMu, this);

  scrollArea->setWidget(new WidgetBoundToDockWidget(plotMuStarMu, graphSetting, this));
  tabWidget->addTab(scrollArea, tr("Graph (µ*, µ)"));

  // set plot (µ*, σ)
  plotMuStarSigma->setTitle(tr("Standard deviation (σ) and mean of the absolute value (µ*) of the elementary effects"));
  plotMuStarSigma->setAxisTitle(QwtPlot::yLeft, tr("σ"));
  plotMuStarSigma->legend()->setToolTip(tr("Coefficient of variation cv = σ / µ*"));
  connect(plotMuStarSigma, QOverload<>::of(&MorrisPlot::selectedPointsChanged), this, &MorrisResultWidget::updateSelectedPointsFromMuSigma);
  connect(this, &MorrisResultWidget::noEffectBoundaryChanged, plotMuStarSigma, &MorrisPlot::updateVerticalMarkerValue);
  connect(this, &MorrisResultWidget::updateSelectedMarkerRequested, plotMuStarSigma, &MorrisPlot::updateFakeSelectedMarkerTitle);
  connect(this, &MorrisResultWidget::updateUnselectedMarkerRequested, plotMuStarSigma, &MorrisPlot::updateFakeUnSelectedMarkerTitle);

  // - curve cv = 1
  QVector<QPointF> points1(2);
  const Scalar maxPoint = std::max(maxStdEffect, maxMeanStarEffect) * 1.02;
  points1[0] = QPointF(0., 0.);
  points1[1] = QPointF(maxPoint, maxPoint);
  // Okabe-Ito: dark blue (selected), vermillion (unselected) — luminance-distinct
  plotMuStarSigma->plotCurve(points1, QPen(QColor("#0072B2")), QwtPlotCurve::Lines, 0, tr("cv = 1"), true);
  // - curve cv = 0.5
  points1[1] = QPointF(maxPoint, 0.5 * maxPoint);
  plotMuStarSigma->plotCurve(points1, QPen(QColor("#0072B2"), 1, Qt::DashDotLine), QwtPlotCurve::Lines, 0, tr("cv = 0.5"), true);

  // set plot (µ*, µ)
  plotMuStarMu->setTitle(tr("Mean (µ) and mean of the absolute value (µ*) of the elementary effects"));
  plotMuStarMu->setAxisTitle(QwtPlot::yLeft, tr("µ"));
  connect(plotMuStarMu, QOverload<>::of(&MorrisPlot::selectedPointsChanged), this, &MorrisResultWidget::updateSelectedPointsFromMuMu);
  connect(this, &MorrisResultWidget::noEffectBoundaryChanged, plotMuStarMu, &MorrisPlot::updateVerticalMarkerValue);
  connect(this, &MorrisResultWidget::updateSelectedMarkerRequested, plotMuStarMu, &MorrisPlot::updateFakeSelectedMarkerTitle);
  connect(this, &MorrisResultWidget::updateUnselectedMarkerRequested, plotMuStarMu, &MorrisPlot::updateFakeUnSelectedMarkerTitle);

  // - curve µ = µ*
  QVector<QPointF> points(2);
  const Scalar maxPoint2 = std::max(maxMeanEffect, maxMeanStarEffect) * 1.02;
  points[0] = QPointF(0., 0.);
  points[1] = QPointF(maxPoint2, maxPoint2);
  plotMuStarMu->plotCurve(points, QPen(QColor("#0072B2")), QwtPlotCurve::Lines, 0, tr("µ = ± µ*"), true);
  // - curve µ = 0.5 µ*
  points[1] = QPointF(maxPoint2, maxPoint2 * 0.5);
  plotMuStarMu->plotCurve(points, QPen(QColor("#0072B2"), 1, Qt::DashDotLine), QwtPlotCurve::Lines, 0, tr("µ = ± 0.5 µ*"), true);
  // - curve µ = -µ*
  points[1] = QPointF(maxPoint2, - maxPoint2);
  plotMuStarMu->plotCurve(points, QPen(QColor("#0072B2")), QwtPlotCurve::Lines, 0, "", true);
  // - curve µ = -0.5 µ*
  points[1] = QPointF(maxPoint2, - maxPoint2 * 0.5);
  plotMuStarMu->plotCurve(points, QPen(QColor("#0072B2"), 1, Qt::DashDotLine), QwtPlotCurve::Lines, 0, "", true);

  // points markers for plot (µ*, σ) and (µ*, µ)
  for (UnsignedInteger i = 0; i < nbInVar; ++i)
  {
    // Amber (#E69F00) for selected: clearly distinct from blue reference lines and vermillion unselected
    const QPen markerPen = (result_.getInputsSelection(outputIndex_)[i] > 0 ? QPen(QColor("#E69F00")) : QPen(QColor("#D55E00")));

    // markers graph (µ*, σ)
    const QPointF pt(result_.getMeanAbsoluteElementaryEffects(outputIndex_)[i], result_.getStandardDeviationElementaryEffects(outputIndex_)[i]);
    markersMuSigma_.append(new PlotMarker(plotMuStarSigma, markerPen, pt, names[i]));

    // markers graph (µ*, µ)
    const QPointF pt2(result_.getMeanAbsoluteElementaryEffects(outputIndex_)[i], result_.getMeanElementaryEffects(outputIndex_)[i]);
    markersMuMu_.append(new PlotMarker(plotMuStarMu, markerPen, pt2, names[i]));
  }

  // update labels with number of un/selected points
  updateLabels();

  // rescale plots
  QList<double> minorTicks(plotMuStarSigma->axisScaleDiv(QwtPlot::yLeft).ticks(QwtScaleDiv::MinorTick));
  double step = minorTicks[1] - minorTicks[0];
  plotMuStarSigma->setAxisScale(QwtPlot::yLeft, - 2 * step, maxPoint);

  minorTicks = plotMuStarSigma->axisScaleDiv(QwtPlot::xBottom).ticks(QwtScaleDiv::MinorTick);
  step = minorTicks[1] - minorTicks[0];
  plotMuStarSigma->setAxisScale(QwtPlot::xBottom, - 1 * step, maxMeanStarEffect + 3 * step);

  minorTicks = plotMuStarMu->axisScaleDiv(QwtPlot::yLeft).ticks(QwtScaleDiv::MinorTick);
  plotMuStarMu->setAxisScale(QwtPlot::xBottom, - 1 * step, maxMeanStarEffect + 3 * step);
  step = minorTicks[1] - minorTicks[0];
  const Scalar maxY = std::max(maxMeanEffect, maxMeanStarEffect);
  plotMuStarMu->setAxisScale(QwtPlot::yLeft, -maxY - 1 * step, maxY + 1 * step);


  // second widget of the splitter : Slider

  QwtSlider* muStarSlider = new QwtSlider(Qt::Horizontal, this);
  muStarSlider->setScalePosition(QwtSlider::LeadingScale);
  muStarSlider->setScale(0, noEffectBoundary / 0.05);
  muStarSlider->setTotalSteps(100);
  muStarSlider->setValue(noEffectBoundary);
  mainSplitter->addWidget(muStarSlider);

  connect(muStarSlider, QOverload<double>::of(&QwtSlider::valueChanged), this, &MorrisResultWidget::updateNoEffectBoundary);


  // third widget of the splitter : tableView

  // table view
  CopyableTableView * tableView = new CopyableTableView;
  CheckableHeaderView * outputTableHeaderView = new CheckableHeaderView;
  tableView->setHorizontalHeader(outputTableHeaderView);
  tableView->horizontalHeader()->setStretchLastSection(true);
  tableView->verticalHeader()->hide();
  tableView->setSortingEnabled(true);

  // table model
  MorrisResultTableModel * model = new MorrisResultTableModel(result_, outputIndex_, MorrisResultTableModel::Edition, tableView);
  connect(this, &MorrisResultWidget::resetTableModel, model, QOverload<>::of(&MorrisResultTableModel::updateData));
  connect(model, &MorrisResultTableModel::selectionChanged, this, &MorrisResultWidget::updateSelectedPointsFromTable);

  // QSortFilterProxyModel
  QSortFilterProxyModel * proxyModel = new QSortFilterProxyModel(tableView);
  proxyModel->setSourceModel(model);
  proxyModel->setSortRole(Qt::UserRole);

  tableView->setModel(proxyModel);
  tableView->resizeColumnsToContents();

  mainSplitter->addWidget(tableView);
  mainSplitter->setStretchFactor(1, 2);
}


void MorrisResultWidget::updateSelectedPointsFromTable()
{
  for (UnsignedInteger i = 0; i < result_.getInputsSelection(outputIndex_).getSize(); ++i)
  {
    const QPen markerPen = result_.getInputsSelection(outputIndex_)[i] > 0 ? QPen(QColor("#E69F00")) : QPen(QColor("#D55E00"));
    markersMuSigma_[i]->updateSymbolColor(markerPen);
    markersMuMu_[i]->updateSymbolColor(markerPen);
  }
  updateLabels();
}


void MorrisResultWidget::updateSelectedPointsFromMuSigma()
{
  Indices selection(markersMuSigma_.size());
  for (int i = 0; i < markersMuSigma_.size(); ++i)
  {
    selection[i] = markersMuSigma_[i]->symbol()->pen().color() == QColor("#D55E00") ? 0 : 1;
    markersMuMu_[i]->updateSymbolColor(selection[i] > 0 ? QPen(QColor("#E69F00")) : QPen(QColor("#D55E00")));
  }
  result_.setInputsSelection(outputIndex_, selection);
  emit resetTableModel();
  updateLabels();
}


void MorrisResultWidget::updateSelectedPointsFromMuMu()
{
  Indices selection(markersMuMu_.size());
  for (int i = 0; i < markersMuMu_.size(); ++i)
  {
    selection[i] = markersMuMu_[i]->symbol()->pen().color() == QColor("#D55E00") ? 0 : 1;
    markersMuSigma_[i]->updateSymbolColor(selection[i] > 0 ? QPen(QColor("#E69F00")) : QPen(QColor("#D55E00")));
  }
  result_.setInputsSelection(outputIndex_, selection);
  emit resetTableModel();
  updateLabels();
}


void MorrisResultWidget::updateNoEffectBoundary(const double value)
{
  result_.setNoEffectBoundary(outputIndex_, value);

  Indices selection(markersMuSigma_.size());
  for (int i = 0; i < markersMuSigma_.size(); ++i)
  {
    selection[i] = markersMuSigma_[i]->xValue() <= value ? 0 : 1;
    markersMuSigma_[i]->updateSymbolColor(selection[i] > 0 ? QPen(QColor("#E69F00")) : QPen(QColor("#D55E00")));
    markersMuMu_[i]->updateSymbolColor(selection[i] > 0 ? QPen(QColor("#E69F00")) : QPen(QColor("#D55E00")));
  }
  result_.setInputsSelection(outputIndex_, selection);

  emit resetTableModel();
  emit noEffectBoundaryChanged(QPointF(value, 0));
  updateLabels();
}


void MorrisResultWidget::updateLabels()
{
  UnsignedInteger selectedCounter = 0;
  UnsignedInteger unselectedCounter = 0;
  for (int i = 0; i < markersMuMu_.size(); ++i)
  {
    if (markersMuMu_[i]->symbol()->pen().color() == QColor("#E69F00"))
      ++selectedCounter;
    else
      ++unselectedCounter;
  }
  emit updateSelectedMarkerRequested(tr("Selected points (%1)").arg(selectedCounter));
  emit updateUnselectedMarkerRequested(tr("Unselected points (%1)").arg(unselectedCounter));
  emit plotItemsChanged();
}
}
