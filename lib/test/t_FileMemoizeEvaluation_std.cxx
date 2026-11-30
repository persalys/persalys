//                                               -*- C++ -*-
/**
 *  @brief The test file of class Function for history mechanism
 *
 *  Copyright 2005-2026 Airbus-EDF-IMACS-ONERA-Phimeca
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
#include <openturns/OT.hxx>
#include <openturns/OTtestcode.hxx>
#include "persalys/FileMemoizeEvaluation.hxx"

using namespace OT;
using namespace OT::Test;
using namespace PERSALYS;

class FooEvaluation : public EvaluationImplementation
{
public:
  FooEvaluation() : EvaluationImplementation() {}

  FooEvaluation * clone() const override
  {
    return new FooEvaluation(*this);
  }

  UnsignedInteger getInputDimension() const override
  {
    return 2;
  }
  UnsignedInteger getOutputDimension() const override
  {
    return 3;
  }

  Point operator()(const Point & inP) const override
  {
    const Scalar x0 = inP[0];
    const Scalar x1 = inP[1];
    if (x1 < 0.0)
      throw InvalidArgumentException(HERE) << "x1<0 at " << inP.__str__();
    const Scalar y0 = x0 + x1;
    const Scalar y1 = x0 * x1;
    const Scalar y2 = y0 + y1;
    return {y0, y1, y2};
  }

  Sample operator()(const Sample & inS) const override
  {
    const UnsignedInteger size = inS.getSize();
    Sample result(size, getOutputDimension());
    Indices okIndices;
    Indices failedIndices;
    Description errors;
    for (UnsignedInteger i = 0; i < size; ++ i)
    {
      try
      {
        result[i] = operator()(inS[i]);
        okIndices.add(i);
      }
      catch (const Exception & exc)
      {
        errors.add(exc.what());
        failedIndices.add(i);
      }
    }
    if (failedIndices.getSize())
      throw BatchFailedException(HERE, failedIndices, errors, okIndices, inS, result.select(okIndices)) << "operator(Sample) partial fail";
    return result;
  }
};


int main(int, char *[])
{
  TESTPREAMBLE;
  OStream fullprint(std::cout);

  try
  {
    remove("cache2.csv");
    FileMemoizeEvaluation g2(new SymbolicEvaluation(Description({"x"}), Description({"y"}), Description(1, "x^3")), "cache2.csv");
    Function f2(g2);
    fullprint << "default gradient=" << f2.getUseDefaultGradientImplementation() << std::endl;
    assert_almost_equal(f2(Point({2.0})), Point({8.0}), 1.0e-12);
    assert_almost_equal(f2(Point({2.0})), Point({8.0}), 1.0e-12);
    assert_equal(f2.getEvaluationCallsNumber(), UnsignedInteger(1));
    assert_equal(g2.getCacheInput().getDimension(), UnsignedInteger(1));
    assert_equal(g2.getCacheOutput().getDimension(), UnsignedInteger(1));
    const Sample cache2(Sample::ImportFromTextFile("cache2.csv", ";"));
    assert_equal(cache2.getDimension(), UnsignedInteger(2));
    assert_equal(cache2.getSize(), UnsignedInteger(1));
    remove("cache2.csv");

    // test Batch exception
    const FileMemoizeEvaluation g3(new FooEvaluation, "cache3.csv");
    const Function f3(g3);
    Sample X(Normal(2).getSample(8) + Point({0.0, 10.0}));
    X.add(Normal(2).getSample(2) + Point({0.0, -10.0}));
    std::cout << X << std::endl;
    try
    {
      f3(X);
    }
    catch (const BatchFailedException & exc)
    {
      assert_equal(exc.getFailedIndices(), Indices({8, 9}));
      assert_equal(exc.getSucceededIndices(), Indices({8, 9}).complement((X.getSize())));

      std::cout << "i_fail=" << exc.getFailedIndices() << std::endl;
      std::cout << "X_fail=" << X.select(exc.getFailedIndices()) << std::endl;
      for (UnsignedInteger i = 0; i < exc.getFailedIndices().getSize(); ++ i)
        std::cout << "i_fail=" << exc.getFailedIndices()[i] << " error=" << exc.getErrorDescription()[i] << std::endl;
      std::cout << "i_ok=" << exc.getSucceededIndices() << std::endl;
      std::cout << "X_ok=" << X.select(exc.getSucceededIndices()) << std::endl;
      std::cout << "Y_ok=" << exc.getOutputSample() << std::endl;
      std::cout << "f(X_ok)=" << f3(X.select(exc.getSucceededIndices())) << std::endl;
      std::cout << "what=" << exc.what() << std::endl;
    }
    remove("cache3.csv");
  }
  catch (const TestFailed & ex)
  {
    std::cerr << ex << std::endl;
    return ExitCode::Error;
  }


  return ExitCode::Success;
}
