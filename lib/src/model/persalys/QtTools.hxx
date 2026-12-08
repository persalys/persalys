//                                               -*- C++ -*-
/**
 *  @brief Qt tools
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
#ifndef PERSALYS_QTTOOLS_HXX
#define PERSALYS_QTTOOLS_HXX

#include "persalys/PhysicalModel.hxx"
#include "persalys/MorrisResult.hxx"
#include "persalys/DesignOfExperimentDefinitionItem.hxx"

#include <openturns/OTType.hxx>

#include <QColor>
#include <QCursor>
#include <QMap>
#include <QObject>

#if QT_VERSION < 0x060000
Q_DECLARE_METATYPE(OT::Point)
Q_DECLARE_METATYPE(OT::Indices)
Q_DECLARE_METATYPE(OT::Description)
Q_DECLARE_METATYPE(OT::Distribution)

Q_DECLARE_METATYPE(PERSALYS::MorrisResult)
Q_DECLARE_METATYPE(PERSALYS::Analysis)
Q_DECLARE_METATYPE(PERSALYS::LimitState)
Q_DECLARE_METATYPE(PERSALYS::DesignOfExperiment)
Q_DECLARE_METATYPE(PERSALYS::DesignOfExperimentDefinitionItem*)
Q_DECLARE_METATYPE(PERSALYS::PhysicalModel)
#endif

namespace PERSALYS
{
/**
 * @class SignalBlocker
 *
 * Class to block signals of widgets.
 */
class PERSALYS_MODEL_API SignalBlocker
{
  QObject* blockedObject_;
  bool previousBlockingStatus_;
public :
  SignalBlocker(QObject* blockedObject, bool block = true);
  ~SignalBlocker();
};

/**
 * @class OverrideCursorGuard
 *
 * Exception-safe RAII guard around QApplication::setOverrideCursor. The
 * application cursor is restored as soon as the guard goes out of scope,
 * even if an exception is thrown.
 */
class PERSALYS_MODEL_API OverrideCursorGuard
{
public:
  explicit OverrideCursorGuard(const QCursor & cursor = Qt::WaitCursor);
  ~OverrideCursorGuard();
  OverrideCursorGuard(const OverrideCursorGuard&) = delete;
  OverrideCursorGuard& operator=(const OverrideCursorGuard&) = delete;
};

class PERSALYS_MODEL_API QtOT
{
public:
  static QStringList DescriptionToStringList(const OT::Description & description);
  static OT::Description StringListToDescription(const QStringList& stringList);
  static QString PointToString(const OT::Point& point);
  static QStringList GetVariableAxisLabels(const PhysicalModel &model, const OT::Description &variableNames);
  static QString FormatDuration(double seconds);
  static QStringList NaturalSorting(const QStringList& list);
};

static const QMap<QString, QString> ApplicationColor
{
  {"darkColor", "#003366"},
  {"mediumColor", "#336699"},
  {"lightColor", "#6699cc"},
  {"lighterColor", "#99ccff"}};
static const QColor DefaultHistogramColor = QColor(127, 172, 210);
static const int MaxVisibleVariableNumber = 12;
static const int RowNumberToScrollTable = 11;
}
#endif
