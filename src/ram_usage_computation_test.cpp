#include "math_extra_algebraic_numbers.h"
#include "math_modular_arithmetic.h"
#include "ram_usage_computation.h"
#include "test.h"

namespace Testing {

bool RamUsageComputationTest::primitives() {
  STACK_TRACE("RamUsageComputationTest::primitives");
  if (RamUsageComputation::byteSize(int(42)) != sizeof(int)) {
    global.fatal << "Failed scalar RAM size test for int." << global.fatal;
  }
  if (RamUsageComputation::byteSize(double(3.14)) != sizeof(double)) {
    global.fatal << "Failed scalar RAM size test for double." << global.fatal;
  }
  return true;
}

bool RamUsageComputationTest::matrix() {
  STACK_TRACE("RamUsageComputationTest::matrix");
  Matrix<Rational> matrix20x20;
  matrix20x20.initialize(20, 20);
  int64_t matrixSize = RamUsageComputation::byteSize(matrix20x20);
  int64_t rawCoefficientsSize = 400 * sizeof(Rational);
  if (matrixSize <= rawCoefficientsSize) {
    global.fatal
    << "20x20 matrix RAM size ("
    << matrixSize
    << ") is not larger than 400 * sizeof(Rational) ("
    << rawCoefficientsSize
    << ")."
    << global.fatal;
  }
  return true;
}

bool RamUsageComputationTest::largeInteger() {
  STACK_TRACE("RamUsageComputationTest::largeInteger");
  // 100! has 525 bits (> 65 bytes, needs at least nine 64-bit limbs).
  Rational factorial100 = Rational::factorial(100);
  int64_t factorialSize = RamUsageComputation::byteSize(factorial100);
  if (factorialSize < 65) {
    global.fatal
    << "100! RAM size ("
    << factorialSize
    << ") is unexpectedly small for a 525-bit integer."
    << global.fatal;
  }
  return true;
}

bool RamUsageComputationTest::algebraicNumber() {
  STACK_TRACE("RamUsageComputationTest::algebraicNumber");
  AlgebraicNumber algZero = AlgebraicNumber::zeroStatic();
  if (
    RamUsageComputation::byteSize(algZero) < static_cast<int64_t>(
      sizeof(AlgebraicNumber)
    )
  ) {
    global.fatal
    << "AlgebraicNumber RAM size smaller than sizeof."
    << global.fatal;
  }
  return true;
}

bool RamUsageComputationTest::elementZmodP() {
  STACK_TRACE("RamUsageComputationTest::elementZmodP");
  ElementZmodP zmodp;
  zmodp.modulus = 101;
  zmodp.value = 42;
  if (
    RamUsageComputation::byteSize(zmodp) < static_cast<int64_t>(
      sizeof(ElementZmodP)
    )
  ) {
    global.fatal
    << "ElementZmodP RAM size smaller than sizeof."
    << global.fatal;
  }
  return true;
}

bool RamUsageComputationTest::polynomial() {
  STACK_TRACE("RamUsageComputationTest::polynomial");
  Polynomial<Rational> polynomial;
  MonomialPolynomial monomialX;
  monomialX.makeEi(0);
  polynomial.addMonomial(monomialX, Rational(1, 2));
  if (
    RamUsageComputation::byteSize(polynomial) <= static_cast<int64_t>(
      sizeof(polynomial)
    )
  ) {
    global.fatal
    << "Polynomial with monomial must own memory through pointers."
    << global.fatal;
  }
  return true;
}

bool RamUsageComputationTest::all() {
  STACK_TRACE("RamUsageComputationTest::all");
  RamUsageComputationTest::primitives();
  RamUsageComputationTest::matrix();
  RamUsageComputationTest::largeInteger();
  RamUsageComputationTest::algebraicNumber();
  RamUsageComputationTest::elementZmodP();
  RamUsageComputationTest::polynomial();
  return true;
}
} // namespace Testing.
