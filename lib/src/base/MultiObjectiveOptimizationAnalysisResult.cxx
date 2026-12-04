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
#include "persalys/MultiObjectiveOptimizationAnalysisResult.hxx"

#include <openturns/PersistentObjectFactory.hxx>

using namespace OT;

namespace PERSALYS
{

CLASSNAMEINIT(MultiObjectiveOptimizationAnalysisResult)
static Factory<MultiObjectiveOptimizationAnalysisResult> Factory_MultiObjectiveOptimizationAnalysisResult;

MultiObjectiveOptimizationAnalysisResult::MultiObjectiveOptimizationAnalysisResult()
  : PersistentObject()
{
}

/* Virtual constructor */
MultiObjectiveOptimizationAnalysisResult* MultiObjectiveOptimizationAnalysisResult::clone() const
{
  return new MultiObjectiveOptimizationAnalysisResult(*this);
}

Collection<Sample> MultiObjectiveOptimizationAnalysisResult::getFronts() const
{
  return fronts_;
}

void MultiObjectiveOptimizationAnalysisResult::setFronts(const Collection<Sample>& fronts)
{
  fronts_ = fronts;
}

Sample MultiObjectiveOptimizationAnalysisResult::getFinalPop() const
{
  return finalPop_;
}

void MultiObjectiveOptimizationAnalysisResult::setFinalPop(const Sample& finalPop)
{
  finalPop_ = finalPop;
}

OptimizationResult MultiObjectiveOptimizationAnalysisResult::getOptimizationResult() const
{
  return optimizationResult_;
}

void MultiObjectiveOptimizationAnalysisResult::setOptimizationResult(const OptimizationResult& result)
{
  optimizationResult_ = result;
}

void MultiObjectiveOptimizationAnalysisResult::save(Advocate & adv) const
{
  PersistentObject::save(adv);
  adv.saveAttribute("fronts_", fronts_);
  adv.saveAttribute("finalPop_", finalPop_);
  adv.saveAttribute("optimizationResult_", optimizationResult_);
}

void MultiObjectiveOptimizationAnalysisResult::load(Advocate & adv)
{
  PersistentObject::load(adv);
  adv.loadAttribute("fronts_", fronts_);
  adv.loadAttribute("finalPop_", finalPop_);
  if (adv.hasAttribute("optimizationResult_"))
    adv.loadAttribute("optimizationResult_", optimizationResult_);
}

String MultiObjectiveOptimizationAnalysisResult::__repr__() const
{
  OSS oss;
  oss << "class=" << GetClassName()
      << " fronts=" << getFronts()
      << " finalPop=" << getFinalPop()
      << " optimizationResult=" << getOptimizationResult();
  return oss;
}

}
