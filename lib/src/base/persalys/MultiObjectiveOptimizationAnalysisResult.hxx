//                                               -*- C++ -*-
/**
 *  @brief Multi-objective optimization result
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
#ifndef PERSALYS_MULTIOBJECTIVEOPTIMIZATIONANALYSISRESULT_HXX
#define PERSALYS_MULTIOBJECTIVEOPTIMIZATIONANALYSISRESULT_HXX

#include "persalys/PersalysPrivate.hxx"

#include <openturns/PersistentObject.hxx>
#include <openturns/Sample.hxx>
#include <openturns/Collection.hxx>
#include <openturns/PersistentCollection.hxx>
#include <openturns/OptimizationResult.hxx>

namespace PERSALYS
{
class PERSALYS_BASE_API MultiObjectiveOptimizationAnalysisResult : public OT::PersistentObject
{
  CLASSNAME
public:
  /** Default constructor */
  MultiObjectiveOptimizationAnalysisResult();

  /** Virtual constructor */
  MultiObjectiveOptimizationAnalysisResult * clone() const override;

  OT::Collection<OT::Sample> getFronts() const;
  void setFronts(const OT::Collection<OT::Sample>& fronts);

  OT::Sample getFinalPop() const;
  void setFinalPop(const OT::Sample& finalPop);

  OT::OptimizationResult getOptimizationResult() const;
  void setOptimizationResult(const OT::OptimizationResult& result);

  /** Method save() stores the object through the StorageManager */
  void save(OT::Advocate & adv) const override;

  /** Method load() reloads the object from the StorageManager */
  void load(OT::Advocate & adv) override;

  /** String converter */
  OT::String __repr__() const override;

private:
  OT::PersistentCollection<OT::Sample> fronts_;
  OT::Sample finalPop_;
  OT::OptimizationResult optimizationResult_;

};
}
#endif
