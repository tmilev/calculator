#include "general_lists.h"
#include "math_extra_semisimple_lie_subalgebras.h"
#include "math_general_polynomial_computations_basic_implementation.h" // IWYU pragma: keep; operator overloading requires this.

class CandidateSemisimpleSubalgebraArbitraryConstants {
public:
  char dynkinType;
  int rank;
  CandidateSemisimpleSubalgebra& output;
  bool loadBuiltInGeneratorHintsE8();
  bool loadBuiltInGeneratorHintsC8();
  bool loadBuiltInGeneratorHintsE6();
  bool loadBuiltInGeneratorHints();
  bool startRealizationWithCartanCentralizerNormalization();
  bool startRealizationWithCartanCentralizerNormalizationInE8();
  CandidateSemisimpleSubalgebraArbitraryConstants(
    CandidateSemisimpleSubalgebra& outputSubalgebra
  ):
  output(outputSubalgebra) {
    this->dynkinType = 0;
    this->rank = 0;
  }
  // Constructs a chevalley generator of the ambient Lie algebra with
  // the given display index.
  ElementSemisimpleLieAlgebra<Polynomial<AlgebraicNumber> > g(
    int displayIndex
  );
  void configurePolynomialSystem();
  void configurePolynomialSystemE8();
  void configurePolynomialSystemC8();
  // Makes a polynomial of the form x_{display_index}.
  Polynomial<AlgebraicNumber> x(int displayIndex) {
    Polynomial<AlgebraicNumber> result;
    result.makeMonomial(
      displayIndex - 1, 1, this->output.owner->ownerField->one()
    );
    return result;
  }
  // Makes a dynkin type A.
  DynkinType A(int dynkinIndex, int rank) const;
  // Makes a dynkin type B.
  DynkinType B(int dynkinIndex, int rank) const;
  // Makes a dynkin type C.
  DynkinType C(int dynkinIndex, int rank) const;
  // Makes dynkin type E.
  DynkinType E(int dynkinIndex, int rank) const;
  // Makes dynkin type G.
  DynkinType G(int dynkinIndex, int rank) const;
};

bool CandidateSemisimpleSubalgebra::
startRealizationWithCartanCentralizerNormalization() {
  CandidateSemisimpleSubalgebraArbitraryConstants constants(*this);
  return constants.startRealizationWithCartanCentralizerNormalization();
}

void CandidateSemisimpleSubalgebra::configurePolynomialSystem() {
  CandidateSemisimpleSubalgebraArbitraryConstants constants(*this);
  return constants.configurePolynomialSystem();
}

bool CandidateSemisimpleSubalgebra::loadBuiltInPartialRealization() {
  CandidateSemisimpleSubalgebraArbitraryConstants constants(*this);
  return constants.loadBuiltInGeneratorHints();
}

void CandidateSemisimpleSubalgebraArbitraryConstants::configurePolynomialSystem
() {
  STACK_TRACE(
    "CandidateSemisimpleSubalgebraArbitraryConstants::"
    "configurePolynomialSystem"
  );
  int maximumPolynomialDivisions = 1000;
  int maximumMonomialOperations = 10000;
  this->output.configuredSystemToSolve.algebraicClosure =
  this->output.owner->ownerField;
  this->output.configuredSystemToSolve.groebner.
  initializeForGroebnerComputation();
  this->output.configuredSystemToSolve.groebner.polynomialOrder.monomialOrder =
  MonomialPolynomial::orderDegreeThenRightSmallerWins();
  DynkinType& embeddedType = this->output.weylNonEmbedded->dynkinType;
  if (embeddedType == C(1, 5)) {
    // Known to run slow in this type.
    maximumPolynomialDivisions = 100;
    maximumMonomialOperations = 2000;
  }
  DynkinType& ambientType = this->output.owner->owner->weylGroup.dynkinType;
  if (ambientType == E(1, 8)) {
    this->configurePolynomialSystemE8();
    return;
  }
  if (ambientType == C(1, 8)) {
    this->configurePolynomialSystemC8();
    return;
  }
  this->output.configuredSystemToSolve.substitutionsProvider.
  oneIsFirstWhenRecursionDepthIsMultipleOf =
  3;
  if (embeddedType.getRank() == 1) {
    maximumPolynomialDivisions = 2000;
    maximumMonomialOperations = 10000;
    this->output.configuredSystemToSolve.substitutionsProvider.
    flagChooseSmallestIndexVariableFirst =
    true;
  }
  std::string embeddingLieAlgebraName = embeddedType.toString();
  if (embeddedType == B(3, 2) && ambientType == E(1, 6)) {
    this->output.configuredSystemToSolve.substitutionsProvider.
    oneIsFirstWhenRecursionDepthIsMultipleOf =
    1;
    this->output.configuredSystemToSolve.hintEquations.addOnTop(x(1) - 1);
    // System known to be contradictory but takes extra computational time.
    maximumPolynomialDivisions = 1000;
    maximumMonomialOperations = 20000;
  }
  this->output.configuredSystemToSolve.groebner.maximumMonomialOperations =
  maximumMonomialOperations;
  this->output.configuredSystemToSolve.groebner.maximumPolynomialDivisions =
  maximumPolynomialDivisions;
}

void CandidateSemisimpleSubalgebraArbitraryConstants::
configurePolynomialSystemC8() {
  STACK_TRACE(
    "CandidateSemisimpleSubalgebraArbitraryConstants::"
    "configurePolynomialSystemC8"
  );
  this->output.configuredSystemToSolve.algebraicClosure =
  this->output.owner->ownerField;
  int& maximumPolynomialDivisions =
  this->output.configuredSystemToSolve.groebner.maximumPolynomialDivisions;
  int& maximumMonomialOperations =
  this->output.configuredSystemToSolve.groebner.maximumMonomialOperations;
  maximumPolynomialDivisions = 1000;
  maximumMonomialOperations = 10000;
  DynkinType& embeddedType = this->output.weylNonEmbedded->dynkinType;
  if (embeddedType == A(16, 1) + A(16, 1)) {
    // System known to be contradictory but takes extra computational time.
    maximumPolynomialDivisions = 20000;
    maximumMonomialOperations = 50000;
    this->output.configuredSystemToSolve.groebner.polynomialOrder.monomialOrder
    =
    MonomialPolynomial::orderLeftLargerWins();
    this->output.notesOnHardCoding =
    "Some of the non-realizable 2A^16_1 "
    "candidates require more operations to prove unsolveable.";
  }
}

void CandidateSemisimpleSubalgebraArbitraryConstants::
configurePolynomialSystemE8() {
  STACK_TRACE(
    "CandidateSemisimpleSubalgebraArbitraryConstants::"
    "configurePolynomialSystemE8"
  );
  this->output.configuredSystemToSolve.algebraicClosure =
  this->output.owner->ownerField;
  int& maximumPolynomialDivisions =
  this->output.configuredSystemToSolve.groebner.maximumPolynomialDivisions;
  int& maximumMonomialOperations =
  this->output.configuredSystemToSolve.groebner.maximumMonomialOperations;
  maximumMonomialOperations = 10000;
  maximumPolynomialDivisions = 1000;
  DynkinType& embeddedType = this->output.weylNonEmbedded->dynkinType;
  this->output.configuredSystemToSolve.substitutionsProvider.
  oneIsFirstWhenRecursionDepthIsMultipleOf =
  3;
  if (embeddedType.getRank() == 1) {
    maximumPolynomialDivisions = 2000;
    maximumMonomialOperations = 10000;
    this->output.configuredSystemToSolve.substitutionsProvider.
    flagChooseSmallestIndexVariableFirst =
    true;
  }
  std::string embeddingLieAlgebraName = embeddedType.toString();
  if (embeddedType == A(20, 1) + A(4, 1)) {
    // System known to be contradictory but takes extra computational time.
    maximumPolynomialDivisions = 2000;
    maximumMonomialOperations = 10000;
  }
  if (embeddedType == A(16, 1) + A(8, 1)) {
    maximumPolynomialDivisions = 200;
    maximumMonomialOperations = 400;
  }
  if (embeddedType == A(84, 1) + A(4, 1)) {
    maximumPolynomialDivisions = 1000;
    maximumMonomialOperations = 10000;
    this->output.configuredSystemToSolve.substitutionsProvider.
    oneIsFirstWhenRecursionDepthIsMultipleOf =
    0;
  }
  if (embeddedType == A(28, 1) + A(3, 1) + A(3, 1)) {
    // System known to be contradictory.
    maximumPolynomialDivisions = 10000;
    maximumMonomialOperations = 40000;
    this->output.configuredSystemToSolve.substitutionsProvider.
    oneIsFirstWhenRecursionDepthIsMultipleOf =
    0;
  }
  if (embeddedType == A(36, 1) + A(4, 1)) {
    this->output.configuredSystemToSolve.substitutionsProvider.
    oneIsFirstWhenRecursionDepthIsMultipleOf =
    2;
  }
  if (embeddedType == A(22, 1) + A(2, 1)) {
    // Has multiple h candidates, some of them do not yield solutions.
    maximumPolynomialDivisions = 10000;
    maximumMonomialOperations = 40000;
  }
  if (
    embeddedType == A(14, 1) + A(2, 1) &&
    this->output.cartanElementsScaledToActByTwo[1] == List<Rational>(
      {0, 1, 1, 2, 1, 0, 1, 1}
    )
  ) {
    // System known to be contradictory.
    maximumPolynomialDivisions = 40000;
    maximumMonomialOperations = 40000;
  }
  if (embeddedType == A(12, 1) + A(4, 1)) {
    maximumPolynomialDivisions = 20000;
    maximumMonomialOperations = 20000;
    this->output.configuredSystemToSolve.groebner.polynomialOrder.monomialOrder
    =
    MonomialPolynomial::orderDegreeThenLeftLargerWins();
  }
  if (embeddedType == A(9, 1) + A(9, 1)) {
    this->output.configuredSystemToSolve.groebner.polynomialOrder.monomialOrder
    =
    MonomialPolynomial::orderDegreeThenLeftLargerWins();
  }
  if (
    embeddedType == A(7, 1) + A(2, 1) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({1, 1, 0, 1, 1, 1, 1, 1})
    )
  ) {
    // The system is contradictory but harder to prove so.
    maximumPolynomialDivisions = 200000;
    maximumMonomialOperations = 1000000;
  }
  if (
    embeddedType == A(7, 1) + A(1, 1) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({0, 1, 0, 1, 1, 1, 1, 1})
    )
  ) {
    maximumMonomialOperations = 2000000;
    maximumPolynomialDivisions = 2000000;
  }
  if (embeddedType == A(7, 1) + A(1, 1) + A(1, 1)) {
    maximumMonomialOperations = 2000000;
    maximumPolynomialDivisions = 2000000;
    this->output.notesOnHardCoding =
    "This type can be shown to be impossible: "
    "the centalizer of A_1^7 is of type G_2^2+A_1^1";
  }
  if (embeddedType == B(6, 2)) {
    // System is contradictory.
    maximumMonomialOperations = 200000;
    maximumPolynomialDivisions = 200000;
  }
  if (
    embeddedType == A(5, 1) + A(4, 1) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({0, 3, 3, 5, 4, 3, 2, 0})
    )
  ) {
    maximumMonomialOperations = 10000;
    maximumPolynomialDivisions = 50000;
    this->output.notesOnHardCoding =
    "Needs extra computational time to show it's impossible.";
  }
  if (
    embeddedType == A(5, 1) + A(3, 1) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({0, 2, 2, 4, 4, 3, 2, 0})
    )
  ) {
    maximumMonomialOperations = 10000;
    maximumPolynomialDivisions = 50000;
    this->output.notesOnHardCoding =
    "Needs extra computational time to show it's impossible.";
  }
  if (
    embeddedType == A(4, 1) + A(4, 1) + A(4, 1) &&
    this->output.cartanElementsScaledToActByTwo[2].isEqualTo(
      List<Rational>({0, 3, 3, 5, 4, 3, 2, 0})
    )
  ) {
    maximumMonomialOperations = 10000;
    maximumPolynomialDivisions = 50000;
    this->output.notesOnHardCoding =
    "Needs extra computational time to show it's impossible.";
  }
  if (
    embeddedType == A(4, 1) + A(4, 1) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({3, 5, 6, 9, 7, 5, 3, 0})
    )
  ) {
    maximumMonomialOperations = 100000;
    maximumPolynomialDivisions = 100000;
    this->output.notesOnHardCoding =
    "Smaller computational bounds were "
    "not sufficient to prove this case is impossible.";
  }
  if (
    embeddedType == B(4, 2) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({- 4, - 8, - 8, - 12, - 8, - 6, - 4, - 2})
    )
  ) {
    maximumMonomialOperations = 50000;
    maximumPolynomialDivisions = 70000;
    this->output.notesOnHardCoding =
    "Smaller computational bounds were "
    "not sufficient to prove this case is impossible.";
  }
  if (embeddedType == A(4, 1) + A(4, 1)) {
    maximumMonomialOperations = 100000;
    maximumPolynomialDivisions = 100000;
    this->output.notesOnHardCoding =
    "Smaller computational bounds were "
    "not sufficient to prove this case is impossible.";
  }
  if (embeddedType == B(3, 2) + A(2, 1) + A(2, 1)) {
    this->output.notesOnHardCoding =
    "Computation took too long, so hard-coded some hints. ";
    maximumMonomialOperations = 40000;
    maximumPolynomialDivisions = 10000;
  }
}

bool CandidateSemisimpleSubalgebraArbitraryConstants::loadBuiltInGeneratorHints
() {
  if (
    !this->output.getAmbientWeyl().dynkinType.isSimple(
      &this->dynkinType, &this->rank
    )
  ) {
    return false;
  }
  if (dynkinType == 'E' && rank == 6) {
    return
    CandidateSemisimpleSubalgebraArbitraryConstants::
    loadBuiltInGeneratorHintsE6();
  }
  if (dynkinType == 'E' && rank == 8) {
    return
    CandidateSemisimpleSubalgebraArbitraryConstants::
    loadBuiltInGeneratorHintsE8();
  }
  if (dynkinType == 'C' && rank == 8) {
    return
    CandidateSemisimpleSubalgebraArbitraryConstants::
    loadBuiltInGeneratorHintsC8();
  }
  return false;
}

bool CandidateSemisimpleSubalgebraArbitraryConstants::
loadBuiltInGeneratorHintsE6() {
  DynkinType& typeToBeRealized = this->output.weylNonEmbedded->dynkinType;
  if (typeToBeRealized == A(36, 1)) {
    this->output.unknownNegativeGenerators[0] =
    g(- 6) + g(- 7) + g(- 8) + g(- 9) + g(- 10) + g(- 19);
    return true;
  }
  if (typeToBeRealized == A(8, 1) + A(4, 1)) {
    this->output.unknownNegativeGenerators[0] =
    g(- 12) + g(- 18) + g(- 20) + g(- 21) + g(- 22);
    this->output.unknownNegativeGenerators[1] = g(- 10) + g(- 13) + g(- 19);
  }
  return false;
}

bool CandidateSemisimpleSubalgebraArbitraryConstants::
startRealizationWithCartanCentralizerNormalization() {
  if (
    !this->output.getAmbientWeyl().dynkinType.isSimple(
      &this->dynkinType, &this->rank
    )
  ) {
    return false;
  }
  if (this->dynkinType == 'E' && this->rank == 8) {
    return this->startRealizationWithCartanCentralizerNormalizationInE8();
  }
  return false;
}

bool CandidateSemisimpleSubalgebraArbitraryConstants::
startRealizationWithCartanCentralizerNormalizationInE8() {
  // DynkinType& type = this->output.weylNonEmbedded->dynkinType;
  // if (type == A(6, 1) + A(6, 1)) {
  // // The centralizer of A^6_1 is of type A^6_1 + B_3.
  // // Therefore the centralizer of 2A^6_1 is of type B_3, so, of rank 3.
  // this->output.centralizerRank = 3;
  // return true;
  // }
  return false;
}

bool CandidateSemisimpleSubalgebraArbitraryConstants::
loadBuiltInGeneratorHintsC8() {
  DynkinType& type = this->output.weylNonEmbedded->dynkinType;
  if (type == A(14, 1)) {
    this->output.unknownNegativeGenerators.clear();
    this->output.unknownNegativeGenerators.addOnTop(
      g(- 45) + g(- 47) + g(- 49) + g(- 57) + g(- 60) + g(- 70) + g(- 82)
    );
    return true;
  }
  if (
    type == A(40, 1) + A(8, 1) &&
    this->output.hasHsScaledByTwo(
      {{10, 16, 18, 20, 22, 24, 26, 14}, {0, 0, 4, 4, 4, 4, 4, 0}}
    )
  ) {
    this->output.notesOnHardCoding =
    "Computation was solved by solver quickly when ran in isolation "
    "but consumed too much RAM when ran in the full computation run. ";
    this->output.configuredSystemToSolve.groebner.maximumMonomialOperations =
    10000;
    this->output.configuredSystemToSolve.groebner.maximumPolynomialDivisions =
    10000;
    this->output.unknownNegativeGenerators[0] =
    g(- 1) + g(- 24) + g(- 34) + g(- 37) + g(- 38) + g(- 44);
    this->output.unknownNegativeGenerators[1] = - g(- 11) + g(- 20);
    return true;
  }
  // type 2A_1^16
  if (
    this->output.hasHsScaledByTwo(
      {{4, 8, 12, 16, 16, 16, 16, 8}, {2, 4, 2, 0, 6, 8, 10, 6}}
    )
  ) {
    this->output.notesOnHardCoding =
    "Computation was very slow "
    "with default computational limits, "
    "quickly handled by solver once these were relaxed.";
    this->output.configuredSystemToSolve.groebner.maximumMonomialOperations =
    10000;
    this->output.configuredSystemToSolve.groebner.maximumPolynomialDivisions =
    100000;
    this->output.unknownNegativeGenerators[0] =
    g(- 24) + g(- 35) *(- 9) + g(- 40) * 3 + g(- 42) + g(- 43);
    this->output.unknownNegativeGenerators[1] =
    g(- 8) + g(- 9) + g(- 10) + g(- 15) * "1/3" + g(- 20) + g(- 34);
    return true;
  }
  return false;
}

bool CandidateSemisimpleSubalgebraArbitraryConstants::
loadBuiltInGeneratorHintsE8() {
  DynkinType& type = this->output.weylNonEmbedded->dynkinType;
  if (type == A(14, 1)) {
    this->output.unknownNegativeGenerators.clear();
    this->output.unknownNegativeGenerators.addOnTop(
      g(- 45) + g(- 47) + g(- 49) + g(- 57) + g(- 60) + g(- 70) + g(- 82)
    );
    return true;
  }
  if (
    type == A(84, 1) + A(4, 1) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({24, 35, 47, 70, 57, 44, 30, 15})
    )
  ) {
    this->output.unknownNegativeGenerators[0] =
    g(- 21) + g(- 22) + g(- 23) * 12 + g(- 24) + g(- 26) + g(- 27) + g(- 31);
    return true;
  }
  if (
    type == A(62, 1) + A(2, 1) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({0, 0, 0, 1, 2, 1, 0, 0})
    )
  ) {
    this->output.unknownNegativeGenerators[0] =
    g(- 8) +
    g(- 25) +
    g(- 30) +
    g(- 31) +
    g(- 34) +
    g(- 37) +
    g(- 38) +
    g(- 39) +
    g(- 40) +
    g(- 45);
    this->output.unknownNegativeGenerators[1] = - g(- 5) + g(- 20);
    return true;
  }
  if (
    type == A(62, 1) + A(1, 1) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({0, 1, 1, 2, 2, 1, 0, 0})
    )
  ) {
    this->output.unknownNegativeGenerators[0] =
    g(- 8) +
    g(- 21) +
    g(- 28) +
    g(- 32) +
    g(- 35) +
    g(- 37) +
    g(- 38) +
    g(- 41) +
    g(- 44) +
    g(- 45) *(- 9);
    this->output.unknownNegativeGenerators[1] = g(- 46);
    return true;
  }
  if (
    type == A(60, 1) + A(1, 1) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({0, 1, 1, 2, 2, 1, 0, 0})
    )
  ) {
    this->output.unknownNegativeGenerators[0] =
    g(- 8) + g(- 34) + g(- 35) + g(- 37) + g(- 38);
    this->output.unknownNegativeGenerators[1] = g(- 46);
    return true;
  }
  if (
    type == A(38, 1) + A(1, 1) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({0, 0, 0, 1, 1, 1, 0, 0})
    )
  ) {
    this->output.unknownNegativeGenerators[0] =
    g(- 31) +
    g(- 33) +
    g(- 37) *(- 3) +
    g(- 38) * 3 +
    g(- 40) +
    g(- 42) +
    g(- 43);
    this->output.unknownNegativeGenerators[1] = g(- 20);
    return true;
  }
  if (
    type == A(37, 1) + A(3, 1) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({0, 1, 1, 2, 0, 1, 0, 0})
    )
  ) {
    this->output.unknownNegativeGenerators[0] =
    g(- 28) +
    g(- 32) +
    g(- 34) +
    g(- 35) +
    g(- 36) +
    g(- 37) +
    g(- 38) +
    g(- 46) - g(- 50);
    this->output.unknownNegativeGenerators[1] =
    g(- 4) + g(- 6) + g(- 11) + g(- 17);
    return true;
  }
  if (
    type == A(36, 1) + A(28, 1) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({16, 22, 30, 44, 36, 28, 20, 10})
    )
  ) {
    this->output.unknownNegativeGenerators[0] =
    g(- 28) +
    g(- 32) +
    g(- 36) +
    g(- 41) +
    g(- 42) +
    g(- 43) - g(- 44) +
    g(- 50);
    this->output.unknownNegativeGenerators[1] =
    - g(- 4) + g(- 5) + g(- 6) + g(- 17);
    return true;
  }
  if (
    type == A(36, 1) + A(4, 1) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({16, 22, 30, 44, 36, 28, 20, 10})
    )
  ) {
    this->output.unknownNegativeGenerators[0] =
    g(- 28) +
    g(- 32) +
    g(- 36) +
    g(- 41) +
    g(- 42) +
    g(- 43) +
    g(- 44) +
    g(- 50);
    this->output.unknownNegativeGenerators[1] =
    - g(- 12) + g(- 13) + g(- 25) + g(- 39);
    return true;
  }
  if (
    type == A(36, 1) + A(3, 1) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({16, 22, 30, 44, 36, 28, 20, 10})
    )
  ) {
    this->output.unknownNegativeGenerators[0] =
    g(- 28) +
    g(- 32) +
    g(- 36) +
    g(- 41) +
    g(- 42) +
    g(- 43) +
    g(- 44) +
    g(- 50);
    this->output.unknownNegativeGenerators[1] = - g(- 20) - g(- 31) + g(- 33);
    return true;
  }
  if (
    type == A(34, 1) + A(6, 1) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({1, 2, 0, 2, 2, 0, 1, 0})
    )
  ) {
    this->output.unknownNegativeGenerators[0] =
    g(- 29) +
    g(- 38) * 5 +
    g(- 40) *(- 2) +
    g(- 41) * 7 +
    g(- 44) +
    g(- 45) +
    g(- 46) +
    g(- 48);
    this->output.unknownNegativeGenerators[1] =
    g(- 1) + g(- 2) + g(- 5) *(- 6) + g(- 7) - g(- 12);
    return true;
  }
  if (
    type == A(32, 1) + A(8, 1) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({2, 0, 4, 4, 4, 4, 2, 0})
    )
  ) {
    this->output.unknownNegativeGenerators[0] =
    g(- 36) + g(- 38) + g(- 41) + g(- 44) + g(- 46) + g(- 48) + g(- 59);
    this->output.unknownNegativeGenerators[1] =
    g(- 6) + g(- 11) + g(- 21) * 2 + g(- 24) * 2 + g(- 28);
    return true;
  }
  if (
    type == A(30, 1) + A(10, 1) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({14, 20, 27, 40, 33, 26, 18, 10})
    ) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({0, 4, 3, 6, 3, 0, 0, 0})
    )
  ) {
    this->output.unknownNegativeGenerators[0] =
    g(- 8) + g(- 45) + g(- 57) + g(- 58) + g(- 59) + g(- 60);
    this->output.unknownNegativeGenerators[1] = g(- 2) + g(- 11) + g(- 12);
    return true;
  }
  if (
    type == A(30, 1) + A(10, 1) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({14, 21, 28, 42, 34, 26, 18, 9})
    ) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({2, 1, 2, 0, 2, 2, 0, 1})
    )
  ) {
    this->output.unknownNegativeGenerators[0] =
    g(- 40) + g(- 41) + g(- 42) + g(- 43) + g(- 44) + g(- 45) + g(- 46);
    this->output.unknownNegativeGenerators[1] =
    g(- 1) - g(- 2) + g(- 3) * 2 - g(- 5) + g(- 6) * 2 + g(- 8);
    return true;
  }
  if (
    type == A(25, 1) + A(15, 1) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({13, 19, 26, 38, 31, 24, 16, 8})
    ) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({1, 3, 0, 4, 3, 0, 2, 2})
    )
  ) {
    this->output.unknownNegativeGenerators[0] =
    g(- 44) + g(- 45) + g(- 46) + g(- 47) + g(- 48) + g(- 49) + g(- 50);
    this->output.unknownNegativeGenerators[1] =
    g(- 1) + g(- 2) *(- 3) + g(- 4) *(- 2) - g(- 5) - g(- 7) + g(- 8) *(- 2);
    return true;
  }
  if (
    type == A(24, 1) + A(16, 1) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({12, 18, 24, 36, 30, 24, 16, 8})
    ) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({4, 4, 6, 8, 4, 0, 2, 2})
    )
  ) {
    this->output.unknownNegativeGenerators[0] =
    g(- 36) +
    g(- 40) +
    g(- 42) +
    g(- 43) +
    g(- 45) +
    g(- 47) +
    g(- 54) * 2 - g(- 57);
    this->output.unknownNegativeGenerators[1] =
    g(- 4) +
    g(- 7) +
    g(- 8) +
    g(- 9) +
    g(- 11) +
    g(- 12) * 3 +
    g(- 17) +
    g(- 18) * 3 - g(- 19);
    return true;
  }
  if (
    type == A(24, 1) + A(15, 1) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({12, 18, 24, 36, 30, 24, 16, 8})
    ) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({4, 4, 6, 7, 4, 0, 2, 2})
    )
  ) {
    this->output.unknownNegativeGenerators[0] =
    g(- 40) * 3 +
    g(- 42) * 3 +
    g(- 43) * 3 +
    g(- 51) *(- 3) +
    g(- 52) +
    g(- 54) * 2;
    this->output.unknownNegativeGenerators[1] =
    g(- 1) * 3 + g(- 7) * 3 + g(- 8) * 3 + g(- 17) * 3 - g(- 18) + g(- 19) * 3;
    return true;
  }
  if (
    type == A(22, 1) + A(2, 1) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({12, 18, 24, 36, 29, 22, 15, 8})
    ) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({0, 0, 0, 0, 1, 2, 1, 0})
    )
  ) {
    this->output.unknownNegativeGenerators[0] =
    g(- 42) + g(- 43) + g(- 45) + g(- 46) + g(- 48) + g(- 59) + g(- 64);
    this->output.unknownNegativeGenerators[1] = - g(- 13) + g(- 14);
    return true;
  }
  if (
    type == A(20, 1) + A(1, 1) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({12, 16, 22, 32, 26, 20, 14, 8})
    ) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({0, 1, 1, 2, 2, 2, 1, 0})
    )
  ) {
    this->output.unknownNegativeGenerators[0] =
    g(- 22) + g(- 40) + g(- 42) + g(- 43) + g(- 52) + g(- 58) *(- 6);
    this->output.unknownNegativeGenerators[1] = g(- 60);
    return true;
  }
  if (
    type == A(16, 1) + A(6, 1) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({10, 16, 20, 30, 24, 18, 12, 6})
    ) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({2, 0, 3, 4, 4, 4, 3, 2})
    )
  ) {
    this->output.unknownNegativeGenerators[0] =
    g(- 45) - g(- 51) +
    g(- 52) +
    g(- 53) +
    g(- 55) +
    g(- 56) +
    g(- 57) +
    g(- 60) +
    g(- 64);
    this->output.unknownNegativeGenerators[1] =
    g(- 16) * 2 + g(- 20) - g(- 27) + g(- 28) - g(- 29);
    return true;
  }
  if (
    type == B(12, 2) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({9, 13, 18, 26, 21, 16, 11, 6})
    ) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({- 4, - 5, - 9, - 11, - 8, - 6, - 4, - 3})
    )
  ) {
    this->output.unknownNegativeGenerators[0] =
    g(- 55) +
    g(- 61) +
    g(- 62) +
    g(- 68) +
    g(- 69) +
    g(- 70) +
    g(- 71) +
    g(- 76);
    this->output.unknownNegativeGenerators[1] =
    g(39) * "89/36" - g(35) * "1/3" - g(33) * "7/3" +
    g(32) +
    g(31) * "11/36" - g(25) * "1/3" +
    g(23) * 2 - g(22) +
    g(15);
    return true;
  }
  if (
    type == G(4, 2) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({
          3,
          Rational(13, 3),
          6,
          Rational(26, 3),
          7,
          Rational(16, 3),
          Rational(11, 3),
          2
        })
    ) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({- 4, - 6, - 9, - 12, - 9, - 7, - 5, - 3})
    )
  ) {
    this->output.unknownNegativeGenerators[0] =
    g(- 55) + g(- 57) + g(- 62) + g(- 69) + g(- 75) + g(- 76);
    this->output.unknownNegativeGenerators[1] =
    g(93) + g(91) + g(86) + g(78) *(- 3) + g(77);
    return true;
  }
  if (
    type == A(12, 1) + A(4, 1) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({8, 12, 16, 24, 20, 16, 12, 6})
    ) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({2, 4, 4, 6, 4, 2, 0, 0})
    )
  ) {
    this->output.notesOnHardCoding =
    "1. Computation was running very slow (12 hours +), "
    "hence decided to solve manually.\n"
    "2. Solved the subsystem for A^12_1 with the "
    "polynomial solver, randomly seeding by hand "
    "x_1=0; x_2=1; x_3=1; x_4=1; x_5=0; x_6=0;\n"
    "3. The resulting solution for A^12_1 resulted in a contradictory "
    "system.\n"
    "4. Removed all positive generator coefficients from the solution "
    "and plugged in the values for x_1, ... , x_30 as hints for the full "
    "system.\n"
    "5. The polynomial solver quickly solved for the remaining variables "
    "resulting in the solution below.";
    this->output.unknownNegativeGenerators[0] =
    g(- 41) + g(- 42) + g(- 47) + g(- 70) + g(- 73) + g(- 78);
    this->output.unknownNegativeGenerators[1] =
    g(- 10) + g(- 30) + g(- 46) + g(- 51) + g(- 52);
    return true;
  }
  if (
    type == A(9, 2) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({8, 11, 15, 22, 18, 14, 10, 5})
    ) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({- 4, - 4, - 6, - 8, - 6, - 4, - 5, - 1})
    )
  ) {
    this->output.notesOnHardCoding =
    "1. Computation was running very slow and "
    "generating very large coefficients (thousands of digits), "
    "and taking up 10Gb+ of RAM."
    "2. Solved manually as follows."
    "3. Seeding with the first negative generator by the f element of "
    "the default A^9_1 yields contradictory system."
    "4. Seeded the coefficients of the g_-49, g_-65, g_-74 "
    "as the coefficients of the default A_1^9 by specifying the coefficients"
    "x_1, ..., x_12 as 0's and 1's. "
    "5. Left the remaining coefficients unspecified. "
    "6. Exercised the polynomial solver which produced the solution below.";
    this->output.unknownNegativeGenerators[0] =
    g(- 49) + g(- 65) + g(- 74) + g(- 76) + g(- 82) + g(- 93) * 2;
    this->output.unknownNegativeGenerators[1] =
    g(48) * "-1/2" - g(44) +
    g(34) * "5/2" +
    g(30) *(- 5) +
    g(21) * 2 +
    g(16) +
    g(15) +
    g(1) * - 3;
    return true;
  }
  if (
    type == G(3, 2) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({8, 11, 15, 22, 18, 14, 10, 5})
    ) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({- 4, - 5, - 7, - 10, - 8, - 6, - 5, - 2})
    )
  ) {
    this->output.notesOnHardCoding =
    "1. Computation was running out of RAM with standard polynomial solver. \n"
    "2. Solved the subsystem of the sl(2)-subalgebra "
    "corresponding to the first root of G_2. \n"
    "3. Seeded the computation with the coefficients "
    "of the negative root spaces obtained in point 2. "
    "This resulted in a system that is easy to solve "
    "with the standard polynomial solver.";
    this->output.unknownNegativeGenerators[0] =
    g(- 66) + g(- 67) + g(- 74) + g(- 80) + g(- 81);
    return true;
  }
  if (
    type == A(8, 1) + A(4, 1) + A(4, 1) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({8, 10, 14, 20, 16, 12, 8, 4})
    ) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({0, 2, 2, 4, 4, 4, 4, 2})
    ) &&
    this->output.cartanElementsScaledToActByTwo[2].isEqualTo(
      List<Rational>({0, 2, 2, 4, 4, 2, 0, 0})
    )
  ) {
    this->output.notesOnHardCoding =
    "1. Computations of standard solver "
    "were obtaining very large coefficients.\n"
    "2. Solved the subsystem of the first sl(2)-subalgebra. "
    "3. Seeded the computation with the coefficients "
    "of the negative root spaces obtained in point 2, "
    "and got a quick solution.";
    this->output.unknownNegativeGenerators[0] =
    g(- 72) + g(- 73) + g(- 75) + g(- 76);
    return true;
  }
  if (
    type == A(6, 2) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({0, - 3, - 3, - 6, - 6, - 6, - 4, - 2})
    )
  ) {
    this->output.notesOnHardCoding =
    "1. Computations of standard solver "
    "were running slow.\n"
    "2. This type was already realized by the solver without manual intervention, "
    "but for a different cartan subalgebra."
    "2. Hard-coded the same first negative generator as "
    "the one from the already found A_2^6 with different Cartan."
    "3. Ran the solver with this hint and slightly relaxed computational limits, "
    "to get the present solution.";
    this->output.unknownNegativeGenerators[0] =
    g(- 84) + g(- 86) + g(- 87) + g(- 89);
    this->output.unknownNegativeGenerators[1] =
    g(39) * "-1/2" + g(36) * "3/2" + g(35) + g(34) * 2 + g(33) + g(29);
    return true;
  }
  if (
    type == A(6, 1) + A(6, 1) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({2, 1, 2, 2, 1, 0, 2, 2})
    )
  ) {
    this->output.notesOnHardCoding =
    "Solved by setting x_13=1 and letting the solver run. "
    "Solved while trying to prove that "
    "an alternative candidate for 2A^6_1 is unrealizable.";
    this->output.unknownNegativeGenerators[0] =
    g(- 74) + g(- 86) * "1/2" + g(- 87) * "-1/2" + g(- 97);
    this->output.unknownNegativeGenerators[1] =
    g(- 7) *(- 2) + g(- 8) + g(- 23) + g(- 24);
    return true;
  }
  if (
    type == A(4, 1) + A(4, 1) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({4, 4, 6, 8, 6, 4, 2, 0})
    )
  ) {
    this->output.notesOnHardCoding =
    "1. RAM consumption was too high, software was crashing.\n"
    "2. Set up three arbitrarily chosen "
    "f-coefficients of first generator to 1.\n"
    "3. Set up 26 other f-coefficients to 0. "
    "Left 3 f-coefficients of first generator unspecified.\n"
    "4. Ran the polynomial solver to get the present solution. ";
    this->output.unknownNegativeGenerators[0] =
    g(- 61) + g(- 73) + g(- 77) + g(- 108);
    this->output.unknownNegativeGenerators[1] =
    - g(- 1) + g(- 47) + g(- 64) + g(- 69) + g(- 76);
    return true;
  }
  if (
    type == A(4, 1) + A(4, 1) + A(4, 1) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({4, 4, 6, 8, 6, 4, 2, 0})
    ) &&
    this->output.cartanElementsScaledToActByTwo[2].isEqualTo(
      List<Rational>({0, 2, 2, 4, 4, 4, 2, 0})
    )
  ) {
    this->output.notesOnHardCoding =
    "Initialized generators coefficients with zeroes "
    "arbitrarily and ran the solver. ";
    this->output.unknownNegativeGenerators[0] = g(- 79) + g(- 98);
    this->output.unknownNegativeGenerators[1] = g(- 45) + g(- 64);
    this->output.unknownNegativeGenerators[2] = g(- 13) + g(- 48);
    return true;
  }
  if (
    type == A(4, 3) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({- 1, - 4, - 3, - 5, - 3, - 2, - 1, 0})
    ) &&
    this->output.cartanElementsScaledToActByTwo[2].isEqualTo(
      List<Rational>({- 1, 0, 0, - 1, - 2, - 1, 0, - 1})
    )
  ) {
    this->output.notesOnHardCoding =
    "A little help for the solver to speed things up. ";
    this->output.unknownNegativeGenerators[0] =
    g(- 95) * x(1) +
    g(- 97) * x(2) +
    g(- 98) * x(3) +
    g(- 99) * x(4) +
    g(- 100) * x(5) +
    g(- 103) * x(6);
    this->output.unknownNegativeGenerators[1] =
    g(39) * x(7) +
    g(34) +
    g(33) * x(9) +
    g(31) * x(10) +
    g(25) * x(11) +
    g(23) *(- 2);
    this->output.unknownNegativeGenerators[2] =
    g(20) * x(13) +
    g(13) * x(14) +
    g(12) * x(15) +
    g(8) * 2 +
    g(5) * x(17) - g(1);
    return true;
  }
  if (
    type == B(4, 2) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({5, 8, 10, 15, 12, 9, 6, 3})
    ) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({- 4, - 8, - 8, - 12, - 8, - 6, - 4, - 2})
    )
  ) {
    this->output.notesOnHardCoding =
    "Got solution through trial and error "
    "seeding of initial zero values "
    "for the coefficients of the system and running the solver.";
    this->output.unknownNegativeGenerators[0] =
    g(- 95) + g(- 97) *(- 3) + g(- 98) - g(- 103);
    this->output.unknownNegativeGenerators[1] =
    g(51) * x(23) + g(47) * x(26) + g(50) + g(48) + g(37) + g(26);
    return true;
  }
  if (
    type == A(3, 2) + A(10, 1) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({4, 6, 8, 12, 10, 8, 6, 3})
    ) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({- 2, - 3, - 4, - 6, - 5, - 4, - 3, 0})
    ) &&
    this->output.cartanElementsScaledToActByTwo[2].isEqualTo(
      List<Rational>({4, 6, 7, 10, 7, 4, 0, 0})
    )
  ) {
    this->output.notesOnHardCoding =
    "Computation took too long, "
    "seeded a few arbitarily selected zero values"
    "to speed up the solver.";
    this->output.unknownNegativeGenerators[0] =
    g(- 110) * x(7) +
    g(- 108) * x(6) +
    g(- 106) * x(5) +
    g(- 105) * x(4) +
    g(- 104) * x(3) +
    g(- 103) * x(2);
    this->output.unknownNegativeGenerators[1] =
    g(47) * x(14) +
    g(53) * x(13) +
    g(58) * x(12) +
    g(59) * x(11) +
    g(60) * x(10);
    return true;
  }
  if (
    type == A(3, 2) + A(4, 1) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({4, 6, 8, 12, 10, 8, 6, 3})
    ) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({- 2, - 3, - 4, - 6, - 5, - 4, - 3, 0})
    ) &&
    this->output.cartanElementsScaledToActByTwo[2].isEqualTo(
      List<Rational>({2, 4, 4, 6, 4, 2, 0, 0})
    )
  ) {
    this->output.notesOnHardCoding =
    "Computation took too long. "
    "Isolated run of the solver works ok "
    "but consumes too much RAM, "
    "so seeding solution hints.";
    this->output.configuredSystemToSolve.groebner.maximumMonomialOperations =
    50000;
    this->output.configuredSystemToSolve.groebner.maximumMonomialOperations =
    10000;
    this->output.unknownNegativeGenerators[0] = g(- 102) + g(- 106) + g(- 107);
    return true;
  }
  if (
    type == A(3, 2) + A(2, 1) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({4, 6, 8, 12, 10, 8, 6, 3})
    ) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({- 2, - 3, - 4, - 6, - 5, - 4, - 3, 0})
    ) &&
    this->output.cartanElementsScaledToActByTwo[2].isEqualTo(
      List<Rational>({2, 2, 3, 4, 3, 2, 0, 0})
    )
  ) {
    this->output.notesOnHardCoding =
    "Computation took too long, so hard-coded some hints. ";
    this->output.configuredSystemToSolve.groebner.maximumMonomialOperations =
    20000;
    this->output.configuredSystemToSolve.groebner.maximumPolynomialDivisions =
    10000;
    this->output.unknownNegativeGenerators[2] = g(- 51) - g(- 52) + g(- 69);
    return true;
  }
  if (
    type == B(3, 2) &&
    this->output.cartanElementsScaledToActByTwo[0].isEqualTo(
      List<Rational>({4, 6, 8, 12, 10, 8, 6, 3})
    ) &&
    this->output.cartanElementsScaledToActByTwo[1].isEqualTo(
      List<Rational>({- 2, - 4, - 5, - 8, - 7, - 6, - 6, - 2})
    )
  ) {
    this->output.notesOnHardCoding =
    "Computation took too long, so hard-coded some hints. ";
    this->output.configuredSystemToSolve.groebner.maximumMonomialOperations =
    40000;
    this->output.configuredSystemToSolve.groebner.maximumPolynomialDivisions =
    10000;
    this->output.unknownNegativeGenerators[1] =
    g(60) * 2 + g(59) + g(58) + g(15);
    return true;
  }
  if (
    type == G(1, 2) + A(4, 1) &&
    this->output.hasHsScaledByTwo({
        {4, 6, 8, 12, 10, 8, 6, 3},
        {- 2, - 3, - 4, - 6, - 5, - 4, - 3, - 1},
        {2, 4, 4, 6, 4, 2, 0, 0}
      })
  ) {
    this->output.notesOnHardCoding =
    "Computation took too long, so hard-coded some hints. ";
    this->output.configuredSystemToSolve.groebner.maximumMonomialOperations =
    40000;
    this->output.configuredSystemToSolve.groebner.maximumPolynomialDivisions =
    10000;
    this->output.unknownNegativeGenerators[0] = g(- 104) + g(- 105) + g(- 106);
    this->output.unknownNegativeGenerators[1] = g(119);
    this->output.unknownNegativeGenerators[2] = g(- 31) + g(- 38);
    return true;
  }
  return false;
}

ElementSemisimpleLieAlgebra<Polynomial<AlgebraicNumber> >
CandidateSemisimpleSubalgebraArbitraryConstants::g(int displayIndex) {
  ElementSemisimpleLieAlgebra<Polynomial<AlgebraicNumber> > result;
  result.makeGeneratorFromDisplayIndex(
    displayIndex, this->output.getAmbientSemisimpleLieAlgebra()
  );
  return result;
}

DynkinType CandidateSemisimpleSubalgebraArbitraryConstants::A(
  int dynkinIndex, int rank
) const {
  DynkinType result;
  Rational dynkinIndexRational = dynkinIndex;
  result.makeSimpleType('A', rank, &dynkinIndexRational);
  return result;
}

DynkinType CandidateSemisimpleSubalgebraArbitraryConstants::B(
  int dynkinIndex, int rank
) const {
  DynkinType result;
  Rational dynkinIndexRational = dynkinIndex;
  result.makeSimpleType('B', rank, &dynkinIndexRational);
  return result;
}

DynkinType CandidateSemisimpleSubalgebraArbitraryConstants::C(
  int dynkinIndex, int rank
) const {
  DynkinType result;
  Rational dynkinIndexRational = dynkinIndex;
  result.makeSimpleType('C', rank, &dynkinIndexRational);
  return result;
}

DynkinType CandidateSemisimpleSubalgebraArbitraryConstants::G(
  int dynkinIndex, int rank
) const {
  DynkinType result;
  Rational dynkinIndexRational = dynkinIndex;
  result.makeSimpleType('G', rank, &dynkinIndexRational);
  return result;
}

DynkinType CandidateSemisimpleSubalgebraArbitraryConstants::E(
  int dynkinIndex, int rank
) const {
  DynkinType result;
  Rational dynkinIndexRational = dynkinIndex;
  result.makeSimpleType('E', rank, &dynkinIndexRational);
  return result;
}
