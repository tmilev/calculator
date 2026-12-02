#ifndef header_math_general_polynomial_computations_advanced_implementation_ALREADY_INCLUDED
#define header_math_general_polynomial_computations_advanced_implementation_ALREADY_INCLUDED

#include "math_extra_algebraic_numbers.h"
#include "math_general_implementation.h"
#include "math_general_polynomial_computations_basic_implementation.h" // IWYU pragma: keep: breaks g++ 'make optimize=1' build.

template <class Coefficient>
bool GroebnerBasisComputation<Coefficient>::
wrapUpGroebnerOnExceedingComputationLimit(
  List<Polynomial<Coefficient> >& output
) {
  this->getBasis(output);
  for (int i = 0; i < this->basisCandidates.size; i ++) {
    output.addOnTop(this->basisCandidates[i]);
  }
  return false;
}

template <class Coefficient>
bool GroebnerBasisComputation<Coefficient>::wrapUpOnGroebnerBasisSuccess(
  List<Polynomial<Coefficient> >& output
) {
  this->getBasis(output);
  return true;
}

template <class Coefficient>
void GroebnerBasisComputation<Coefficient>::getBasis(
  List<Polynomial<Coefficient> >& output
) {
  output.setSize(this->basis.size);
  this->basis.quickSortAscendingCustom(*this);
  for (int i = 0; i < this->basis.size; i ++) {
    output[i] = this->basis[i].element;
  }
}

template <class Coefficient>
bool GroebnerBasisComputation<Coefficient>::transformToReducedBasis(
  List<Polynomial<Coefficient> >& inputOutput
) {
  STACK_TRACE("GroebnerBasisComputation::transformToReducedBasis");
  this->initializeForGroebnerComputation();
  this->basisCandidates = inputOutput;
  ProgressReport report;
  if (this->flagDoProgressReport) {
    std::stringstream reportStream;
    reportStream
    << "Transforming to reduced (NON-Groebner) basis a system of "
    << this->basisCandidates.size
    << " elements (at the start). ";
    report.report(reportStream.str());
  }
  bool success = this->addAndReducePolynomials();
  if (!success) {
    return this->wrapUpGroebnerOnExceedingComputationLimit(inputOutput);
  }
  return this->wrapUpOnGroebnerBasisSuccess(inputOutput);
}

template <class Coefficient>
std::string GroebnerBasisComputation<Coefficient>::
toStringStatusGroebnerBasisTransformation() {
  std::stringstream out;
  out
  << "Transforming to Groebner basis a system of "
  << this->basisCandidates.size
  << " elements: "
  << this->basisCandidates.toStringCommaDelimited(&this->format);
  return out.str();
}

template <class Coefficient>
void GroebnerBasisComputation<Coefficient>::computeSymmetricDifference(
  GroebnerBasisElement<Coefficient>& left,
  GroebnerBasisElement<Coefficient>& right,
  Polynomial<Coefficient>& output
) {
  int numberOfVariables =
  MathRoutines::maximum(
    left.leadingMonomial.minimalNumberOfVariables(),
    right.leadingMonomial.minimalNumberOfVariables()
  );
  MonomialPolynomial leftShift;
  MonomialPolynomial rightShift;
  for (int k = 0; k < numberOfVariables; k ++) {
    if (left.leadingMonomial(k) > right.leadingMonomial(k)) {
      rightShift.setVariable(
        k, left.leadingMonomial(k) - right.leadingMonomial(k)
      );
      leftShift.setVariable(k, 0);
    } else {
      leftShift.setVariable(
        k, right.leadingMonomial(k) - left.leadingMonomial(k)
      );
      rightShift.setVariable(k, 0);
    }
  }
  output = left.element;
  output.multiplyBy(leftShift, right.leadingCoefficient);
  Polynomial<Coefficient> rightScaled = right.element;
  rightScaled.multiplyBy(rightShift, left.leadingCoefficient);
  output -= rightScaled;
}

template <class Coefficient>
void GroebnerBasisComputation<Coefficient>::
generateOneSymmetricDifferenceCandidate(
  GroebnerBasisElement<Coefficient>& left,
  GroebnerBasisElement<Coefficient>& right
) {
  Polynomial<Coefficient> symmetricDifference;
  this->computeSymmetricDifference(left, right, symmetricDifference);
  this->basisCandidates.addOnTop(symmetricDifference);
  this->computationLimits.numberPolynomialDivisions ++;
}

template <class Coefficient>
bool GroebnerBasisComputation<Coefficient>::
generateSymmetricDifferenceCandidates() {
  STACK_TRACE(
    "GroebnerBasisComputation::generateSymmetricDifferenceCandidates"
  );
  ProgressReport reportProgress(1, "Groebner basis report");
  this->numberOfSymmetricDifferenceRounds ++;
  this->flagGeneratedAllSymmetricDifferenceCandidates = true;
  for (int i = 0; i < this->basis.size; i ++) {
    for (int j = i + 1; j < this->basis.size && i < this->basis.size; j ++) {
      if (reportProgress.tickAndWantReport()) {
        std::stringstream reportStream;
        reportStream
        << "Computing S-poly of depth "
        << this->numberOfSymmetricDifferenceRounds
        << ". Taking s-difference of indices "
        << i + 1
        << " and "
        << j + 1
        << " out of "
        << this->basis.size
        << ".<br>Before proceding to adjoin candidates, "
        << "I have "
        << this->basisCandidates.size
        << " candidates and basis of size "
        << this->basis.size
        << ".";
        reportProgress.report(reportStream.str());
      }
      if (this->basisCandidates.size > this->maximumBasisCandidates) {
        this->flagGeneratedAllSymmetricDifferenceCandidates = false;
        break;
      }
      this->generateOneSymmetricDifferenceCandidate(
        this->basis[i], this->basis[j]
      );
      if (this->limitsExceeded()) {
        return false;
      }
    }
  }
  return true;
}

template <class Coefficient>
void GroebnerBasisComputation<Coefficient>::rescaleLeadingMonomials() {
  for (int i = 0; i < this->basisCandidates.size; i ++) {
    this->basisCandidates[i].scaleNormalizeLeadingMonomial(
      &MonomialPolynomial::orderDefault()
    );
  }
}

template <class Coefficient>
bool GroebnerBasisComputation<Coefficient>::transformToReducedGroebnerBasis(
  List<Polynomial<Coefficient> >& inputOutput, bool rescaleLeadingMonomials
) {
  STACK_TRACE("GroebnerBasisComputation::transformToReducedGroebnerBasis");
  this->initializeForGroebnerComputation();
  this->basisCandidates = inputOutput;
  if (rescaleLeadingMonomials) {
    this->rescaleLeadingMonomials();
  }
  ProgressReport reportStart(1, "Groebner basis start");
  if (this->flagDoProgressReport) {
    reportStart.report(this->toStringStatusGroebnerBasisTransformation());
  }
  this->addAndReducePolynomials();
  if (this->limitsExceeded()) {
    return this->wrapUpGroebnerOnExceedingComputationLimit(inputOutput);
  }
  if (this->basis.size == 1) {
    return this->wrapUpOnGroebnerBasisSuccess(inputOutput);
  }
  do {
    if (!this->generateSymmetricDifferenceCandidates()) {
      return this->wrapUpGroebnerOnExceedingComputationLimit(inputOutput);
    }
    if (!this->addAndReducePolynomials()) {
      return this->wrapUpGroebnerOnExceedingComputationLimit(inputOutput);
    }
    // When flagGeneratedAllSymmetricDifferenceCandidates is false, we
    // had too many basis candidates.
    // This does not imply that we will pop our computational limits, as
    // reducing symmetric difference polynomials may decrease the basis size.
    // Therefore we continue to compute even when
    // this->flagGeneratedAllSymmetricDifferenceCandidates is false with the
    // hope that the number of basis elements will drop.
  } while (
    this->flagFoundNewBasisElements ||
    !this->flagGeneratedAllSymmetricDifferenceCandidates
  );
  bool result = this->wrapUpOnGroebnerBasisSuccess(inputOutput);
  return result;
}

template <class Coefficient>
std::string GroebnerBasisComputation<Coefficient>::toStringPseudoRandomInfo()
const {
  std::stringstream out;
  out
  << "Total pseudorandom basis elements: "
  << this->totalRandomMoves
  << ".";
  return out.str();
}

template <class Coefficient>
std::string GroebnerBasisComputation<Coefficient>::toStringLimits() const {
  std::stringstream out;
  out
  << "There are "
  << this->basisCandidates.size
  << " candidates left to adjoin. "
  << "<br>The current polynomial basis has "
  << this->basis.size
  << " elements. "
  << "<br>Number of polynomial divisions: "
  << this->computationLimits.numberPolynomialDivisions
  << " with a limit of: "
  << this->computationLimits.maximumPolynomialDivisions
  << " computations. ";
  out
  << "<br>Number of monomial operations: "
  << this->computationLimits.numberMonomialOperations
  << ", limit: "
  << this->computationLimits.maximumMonomialOperations
  << ". "
  << "<br>Ram used by largest remainder: "
  << this->computationLimits.currentRAMRemainderMaximum
  << ", limit: "
  << this->computationLimits.maximumRAMPerRemainder
  << ". "
  << "<br>Basis size: "
  << this->basisCandidates.size;
  return out.str();
}

template <class Coefficient>
std::string GroebnerBasisComputation<Coefficient>::
toStringPolynomialBasisStatusLong() {
  return
  this->toStringLimits() +
  "<br>" +
  this->toStringPseudoRandomInfo() +
  "<br>" +
  this->toStringPolynomialBasisStatusShort();
}

template <class Coefficient>
std::string GroebnerBasisComputation<Coefficient>::
toStringPolynomialBasisStatusShort() {
  STACK_TRACE("GroebnerBasisComputation::toStringPolynomialBasisStatusShort");
  std::stringstream out;
  out << "The basis follows.";
  int charactersSoFar = 0;
  int maximumDataCharacters = 0;
  for (int i = 0; i < this->basis.size; i ++) {
    std::string next = this->basis[i].toString(&this->format);
    charactersSoFar += next.size();
    if (charactersSoFar > maximumDataCharacters) {
      out << "<br>... printout too large, suppressing the rest.";
      break;
    }
    out << "<br>" << next;
  }
  out << "<br>There are " << this->basisCandidates.size << " candidates. ";
  if (charactersSoFar > maximumDataCharacters) {
    out << "<br>Printout too large, suppressing. ";
    return out.str();
  }
  for (int i = 0; i < this->basisCandidates.size; i ++) {
    std::string next = this->basisCandidates[i].toString(&this->format);
    charactersSoFar += next.size();
    if (charactersSoFar > maximumDataCharacters) {
      out << "<br>... printout too large, suppressing the rest.";
      break;
    }
    out << "<br>" << next;
  }
  return out.str();
}

template <class Coefficient>
bool GroebnerBasisComputation<Coefficient>::limitsExceeded() {
  if (
    this->computationLimits.maximumRAMPerRemainder > 0 &&
    this->computationLimits.currentRAMRemainderMaximum >
    this->computationLimits.maximumRAMPerRemainder
  ) {
    return true;
  }
  if (
    this->computationLimits.maximumMonomialOperations > 0 &&
    this->computationLimits.maximumMonomialOperations < this->computationLimits
    .numberMonomialOperations
  ) {
    return true;
  }
  if (
    this->computationLimits.maximumPolynomialDivisions > 0 &&
    this->computationLimits.maximumPolynomialDivisions < this->
    computationLimits.numberPolynomialDivisions
  ) {
    return true;
  }
  this->ticksSinceLastRAMMEmoryCheck ++;
  if (this->ticksSinceLastRAMMEmoryCheck >= this->ticksPerRAMMemoryCheck) {
    if (
      this->ramUseExternal != nullptr &&
      this->ramUseExternal->call() > PolynomialSystem<Coefficient>::maxRamUse
    ) {
      return true;
    }
    this->ticksSinceLastRAMMEmoryCheck = 0;
  }
  return false;
}

template <class Coefficient>
int GroebnerBasisComputation<Coefficient>::nextNonReducedPolynomialIndex() {
  int result = this->nextPseudorandomCandidateIndex();
  for (int i = 0; i < this->basisCandidates.size; i ++) {
    Polynomial<Coefficient>& bestCandidate = this->basisCandidates[result];
    const Polynomial<Coefficient>& currentCandidate =
    this->basisCandidates[i];
    if (
      PolynomialSystem<Coefficient>::leftIsBetterSubstitutionThanRight(
        currentCandidate, bestCandidate
      )
    ) {
      result = i;
    }
  }
  return result;
}

template <class Coefficient>
int GroebnerBasisComputation<Coefficient>::nextPseudorandomIndex(int modulus) {
  this->pseudoRandomIndexSeed =
  17 + this->pseudoRandomIndexSeed * this->pseudoRandomIndexSeed;
  if (modulus > 0) {
    this->pseudoRandomIndexSeed %= modulus;
  }
  if (this->pseudoRandomIndexSeed < 0) {
    this->pseudoRandomIndexSeed = 0;
  }
  return this->pseudoRandomIndexSeed;
}

template <class Coefficient>
int GroebnerBasisComputation<Coefficient>::nextPseudorandomCandidateIndex() {
  return this->nextPseudorandomIndex(this->basisCandidates.size);
}

template <class Coefficient>
int GroebnerBasisComputation<Coefficient>::nextPseudorandomBasisIndex() {
  return this->nextPseudorandomIndex(this->basis.size);
}

template <class Coefficient>
bool GroebnerBasisComputation<Coefficient>::maybePushPseudorandomCandidateToTop
() {
  if (this->basisCandidates.size == 0) {
    return false;
  }
  if (this->randomMovePeriod <= 1) {
    return false;
  }
  this->randomMoveCounter ++;
  if (this->randomMoveCounter > this->randomMovePeriod) {
    this->randomMoveCounter = 0;
  }
  if (this->randomMoveCounter != 0) {
    return false;
  }
  int randomIndex1 = this->nextPseudorandomBasisIndex();
  int randomIndex2 = this->nextPseudorandomBasisIndex();
  Polynomial<Coefficient> maybeCandidate;
  this->computeSymmetricDifference(
    this->basis[randomIndex1], this->basis[randomIndex2], maybeCandidate
  );
  if (maybeCandidate.size() > 50) {
    return false;
  }
  this->basisCandidates.addOnTop(maybeCandidate);
  this->computationLimits.numberPolynomialDivisions ++;
  this->totalRandomMoves ++;
  return true;
}

template <class Coefficient>
void GroebnerBasisComputation<Coefficient>::maybeCarryOutPseudorandomMove() {
  if (this->maybePushPseudorandomCandidateToTop()) {
    return;
  }
  this->basisCandidates.swapTwoIndices(
    this->nextNonReducedPolynomialIndex(), this->basisCandidates.size - 1
  );
}

template <class Coefficient>
bool GroebnerBasisComputation<Coefficient>::addAndReduceOnePolynomial() {
  STACK_TRACE("GroebnerBasisComputation::addAndReduceOnePolynomial");
  if (this->basisCandidates.size == 0) {
    return true;
  }
  this->maybeCarryOutPseudorandomMove();
  this->computationLimits.currentRAMRemainderMaximum = 0;
  bool success =
  this->remainderDivisionByBasisFailureAllowed(
    *this->basisCandidates.lastObject(), this->remainderDivision, true
  );
  if (this->limitsExceeded()) {
    return false;
  }
  if (success) {
    this->basisCandidates.removeLastObject();
    return this->addRemainderToBasis();
  }
  return success;
}

template <class Coefficient>
bool GroebnerBasisComputation<Coefficient>::addAndReducePolynomials() {
  STACK_TRACE("GroebnerBasisComputation::addAndReducePolynomials");
  ProgressReport report(200, "Add polynomial");
  ProgressReport reportForPolynomialReduction(200, "Polynomial reduction");
  this->flagFoundNewBasisElements = false;
  while (this->basisCandidates.size > 0) {
    if (this->flagDoProgressReport && report.tickAndWantReport()) {
      report.report(this->toStringPolynomialBasisStatusLong());
    }
    bool success = this->addAndReduceOnePolynomial();
    if (this->limitsExceeded()) {
      return false;
    }
    if (!success && !this->computationLimits.hasPolynomialAndMonomialLimits()) {
      return false;
    }
  }
  return true;
}

template <class Coefficient>
int GroebnerBasisComputation<Coefficient>::minimalNumberOfVariables() const {
  STACK_TRACE("GroebnerBasisComputation::minimalNumberOfVariables");
  int result = 0;
  for (int i = 0; i < this->basis.size; i ++) {
    Polynomial<Coefficient>& current = this->basis[i].element;
    result = MathRoutines::maximum(current.minimalNumberOfVariables(), result);
  }
  for (int i = 0; i < this->basisCandidates.size; i ++) {
    Polynomial<Coefficient>& current = this->basisCandidates[i];
    result = MathRoutines::maximum(current.minimalNumberOfVariables(), result);
  }
  return result;
}

template <class Coefficient>
std::string GroebnerBasisComputation<Coefficient>::toStringLetterOrder(
  int numberOfVariables
) const {
  STACK_TRACE("GroebnerBasisComputation::toStringLetterOrder");
  std::stringstream out;
  if (numberOfVariables < 0) {
    numberOfVariables = this->minimalNumberOfVariables();
  }
  List<MonomialPolynomial> variables;
  out
  << "Variable name(s), sorted. Monomial order: ["
  << this->polynomialOrder.monomialOrder.toString()
  << "]. ";
  variables.setSize(numberOfVariables);
  for (int i = 0; i < variables.size; i ++) {
    variables[i].makeEi(i, 1);
  }
  variables.quickSortAscending(&this->polynomialOrder.monomialOrder);
  FormatExpressions currentFormat = this->format;
  out << "\\(";
  for (int i = numberOfVariables - 1; i >= 0; i --) {
    out << variables[i].toString(&currentFormat);
    if (i != 0) {
      out << " > ";
    }
  }
  out << "\\). ";
  return out.str();
}

template <class Coefficient>
void GroebnerBasisComputation<Coefficient>::oneDivisonSubStepWithBasis(
  Polynomial<Coefficient>& remainder,
  const MonomialPolynomial& leadingMonomial,
  const Coefficient& leadingCoefficient,
  int index,
  ProgressReport* report
) {
  STACK_TRACE("GroebnerBasisComputation::oneDivisonSubStepWithBasis");
  const MonomialPolynomial& leadingMonomialBasis =
  this->basis[index].leadingMonomial;
  const Coefficient& leadingCoefficientBasis =
  this->basis[index].leadingCoefficient;
  MonomialPolynomial quotientMonomial = leadingMonomial;
  quotientMonomial /= leadingMonomialBasis;
  if (!quotientMonomial.hasPositiveOrZeroExponents()) {
    global.fatal
    << "The pivot monomial "
    << "in the polynomial division algorithm has negative exponent(s). "
    << "This is not allowed. "
    << global.fatal;
  }
  if (this->flagDoLogDivision) {
    this->divisionReport.getElement().
    intermediateHighestMonomialDividedByHighestMonomial.addOnTop(
      quotientMonomial
    );
    this->divisionReport.getElement().intermediateSelectedDivisors.addOnTop(
      index
    );
  }
  Polynomial<Coefficient> buffer;
  buffer = this->basis[index].element;
  Coefficient quotientCoefficient = leadingCoefficient;
  quotientCoefficient /= leadingCoefficientBasis;
  if (this->flagDoLogDivision) {
    this->divisionReport.getElement().intermediateCoefficients.addOnTop(
      quotientCoefficient
    );
  }
  buffer.multiplyBy(quotientMonomial, quotientCoefficient);
  if (this->flagStoreQuotients) {
    this->quotients[index].addMonomial(quotientMonomial, quotientCoefficient);
  }
  if (this->flagDoLogDivision) {
    this->divisionReport.getElement().intermediateSubtractands.addOnTop(
      buffer
    );
  }
  if (this->flagDoProgressReport && report != nullptr) {
    std::stringstream out;
    out << this->computationLimits.toString();
    out
    << "<br>Number of intermediate remainders: "
    << this->numberOfIntermediateRemainders
    << "\n<br>Highest remainder monomial: "
    << leadingMonomial.toString()
    << ".\n<br>"
    << "Dividing working remainder monomial "
    << leadingMonomialBasis.toString()
    << " by the leading monomial "
    << leadingMonomialBasis.toString()
    << " of basis element: "
    << index + 1
    << " out of "
    << this->basis.size
    << "\n<br>"
    << remainder.size()
    << " monomials in current remainder.";
    report->report(out.str());
  }
  int ramUsage = RamUsageComputation::byteSize(buffer);
  this->computationLimits.accountRamRemainder(ramUsage);
  remainder -= buffer;
  this->computationLimits.numberMonomialOperations += buffer.size();
  if (this->flagDoLogDivision) {
    this->divisionReport.getElement().intermediateRemainders.addOnTop(
      remainder
    );
    List<MonomialPolynomial> empty;
    this->divisionReport.getElement().intermediateHighlightedMonomials.addOnTop
    (empty);
  }
  this->computationLimits.numberMonomialOperations ++;
}

template <class Coefficient>
bool GroebnerBasisComputation<Coefficient>::oneDivisonStepWithBasis(
  Polynomial<Coefficient>& currentRemainder,
  Polynomial<Coefficient>& remainderResult,
  ProgressReport* report
) {
  STACK_TRACE("GroebnerBasisComputation::oneDivisonStepWithBasis");
  MonomialPolynomial highestMonomial;
  Coefficient leadingCoefficient;
  int indexLeadingMonomial =
  currentRemainder.getIndexLeadingMonomial(
    &highestMonomial, &leadingCoefficient, &this->polynomialOrder.monomialOrder
  );
  if (indexLeadingMonomial == - 1) {
    // Remainder is zero.
    return false;
  }
  for (int i = 0; i < this->basis.size; i ++) {
    if (!highestMonomial.isDivisibleBy(this->basis[i].leadingMonomial)) {
      continue;
    }
    this->numberOfIntermediateRemainders ++;
    this->oneDivisonSubStepWithBasis(
      currentRemainder, highestMonomial, leadingCoefficient, i, report
    );
    int ramUsage = RamUsageComputation::byteSize(currentRemainder);
    this->computationLimits.accountRamRemainder(ramUsage);
    return true;
  }
  remainderResult.addMonomial(highestMonomial, leadingCoefficient);
  if (this->flagDoLogDivision) {
    (
      *this->divisionReport.getElement().intermediateHighlightedMonomials.
      lastObject()
    ).addOnTop(highestMonomial);
  }
  currentRemainder.popMonomial(indexLeadingMonomial);
  this->computationLimits.numberMonomialOperations ++;
  return false;
}

template <class Coefficient>
void GroebnerBasisComputation<Coefficient>::remainderDivisionByBasis(
  const Polynomial<Coefficient>& input,
  Polynomial<Coefficient>& outputRemainder
) {
  this->remainderDivisionByBasisFailureAllowed(input, outputRemainder, false);
}

template <class Coefficient>
std::string GroebnerBasisComputation<Coefficient>::toStringBasisShort() const {
  FormatExpressions formatCopy;
  formatCopy = this->format;
  std::stringstream out;
  if (this->basis.size > 3) {
    out << "Total basis elements: " << this->basis.size << ":\n<br>\n";
  }
  int totalCharacters = 0;
  int maximumCharacters = 500;
  for (const GroebnerBasisElement<Coefficient>& basisElement : this->basis) {
    std::string next = basisElement.toStringShort(&formatCopy);
    totalCharacters += next.size();
    if (totalCharacters > maximumCharacters) {
      out << "\n<br>\n... [output too large]";
      break;
    }
    out << "\n<br>\n" << next;
  }
  return out.str();
}

template <class Coefficient>
bool GroebnerBasisComputation<Coefficient>::
remainderDivisionByBasisFailureAllowed(
  const Polynomial<Coefficient>& input,
  Polynomial<Coefficient>& outputRemainder,
  bool failureAllowed
) {
  // Reference: Cox, Little, O'Shea, Ideals, Varieties and Algorithms, page 62.
  STACK_TRACE(
    "GroebnerBasisComputation::"
    "remainderDivisionByBasisFailureAllowed"
  );
  if (this->flagDoLogDivision) {
    this->divisionReport.getElement().owner = this;
  }
  this->computationLimits.numberPolynomialDivisions ++;
  if (this->flagStoreQuotients) {
    this->quotients.setSize(this->basis.size);
    for (int i = 0; i < this->quotients.size; i ++) {
      this->quotients[i].makeZero();
    }
  }
  ProgressReport reportHeader;
  ProgressReport reportMain;
  ProgressReport reportRemainderSoFar;
  reportRemainderSoFar.ticksPerReport = 50;
  if (this->flagDoProgressReport) {
    std::stringstream reportStream;
    reportStream
    << "Computing remainder of division of:\n<br>\n"
    << input.toStringIfShort(&this->format)
    << "\n<br>by:\n<br>\n"
    << this->toStringBasisShort();
    reportHeader.report(reportStream.str());
  }
  Polynomial<Coefficient> currentRemainder = input;
  outputRemainder.makeZero();
  if (this->flagDoLogDivision) {
    this->divisionReport.getElement().startingPolynomial = currentRemainder;
  }
  if (this->flagDoLogDivision) {
    this->divisionReport.getElement().intermediateCoefficients.size = 0;
    this->divisionReport.getElement().intermediateRemainders.size = 0;
    this->divisionReport.getElement().intermediateSubtractands.size = 0;
    this->divisionReport.getElement().intermediateRemainders.addOnTop(
      currentRemainder
    );
    this->divisionReport.getElement().intermediateHighlightedMonomials.setSize(
      1
    );
    this->divisionReport.getElement().intermediateHighlightedMonomials.
    lastObject()->setSize(0);
  }
  while (!currentRemainder.isEqualToZero()) {
    this->numberOfIntermediateRemainders = 0;
    while (
      this->oneDivisonStepWithBasis(
        currentRemainder, outputRemainder, &reportMain
      )
    ) {
      if (failureAllowed && this->limitsExceeded()) {
        return false;
      }
    }
    if (this->flagDoProgressReport) {
      std::stringstream out;
      out
      << "Last extracted remainder monomial took: "
      << this->numberOfIntermediateRemainders
      << " polynomial divisions.\n"
      << "<br>"
      << currentRemainder.size()
      << " monomials in the working remainder.";
      out
      << "<br>"
      << outputRemainder.size()
      << " monomials in the final output remainder.";
      out << "<br>Current basis: " << this->toStringBasisShort();
      out
      << "<br>Current remainder: "
      << currentRemainder.toString(&this->format);
      reportRemainderSoFar.report(out.str());
    }
  }
  return true;
}

template <class Coefficient>
bool GroebnerBasisComputation<Coefficient>::addRemainderToBasis() {
  STACK_TRACE("GroebnerBasisComputation::addRemainderToBasis");
  if (this->remainderDivision.isEqualToZero()) {
    return true;
  }
  if (this->remainderDivision.isConstant()) {
    this->basisCandidates.clear();
    this->basis.clear();
  }
  this->flagFoundNewBasisElements = true;
  this->remainderDivision.scaleNormalizeLeadingMonomial(
    &this->polynomialOrder.monomialOrder
  );
  MonomialPolynomial newLeadingMonomial;
  this->remainderDivision.getIndexLeadingMonomial(
    &newLeadingMonomial, nullptr, &this->polynomialOrder.monomialOrder
  );
  int writingAtIndex = 0;
  for (int i = 0; i < this->basis.size; i ++) {
    const GroebnerBasisElement<Coefficient>& other = this->basis[i];
    if (other.leadingMonomial.isDivisibleBy(newLeadingMonomial)) {
      this->basisCandidates.addOnTop(other.element);
      continue;
    }
    if (writingAtIndex < i) {
      this->basis[writingAtIndex] = other;
    }
    writingAtIndex ++;
  }
  this->basis.setSize(writingAtIndex);
  this->addBasisElementNoReduction(this->remainderDivision);
  return true;
}

template <class Coefficient>
PolynomialDivisionReport<Coefficient>::PolynomialDivisionReport() {
  this->highlightAllMonomialsFinalRemainder = - 1;
  this->firstIndexLatexSlide = - 1;
  this->owner = nullptr;
}

template <class Coefficient>
PolynomialSystem<Coefficient>::PolynomialSystem() {
  this->algebraicClosure = nullptr;
  this->numberOfSerreSystemComputations = 0;
  this->recursionCounterSerreLikeSystem = 0;
  this->numberOfVariablesToSolveForStart = - 1;
  this->numberOfVariablesToSolveForAfterReduction = 0;
  this->flagTryDirectlySolutionOverAlgebraicClosure = false;
  this->flagUseMonomialBranchingOptimization = true;
  this->flagSystemProvenToHaveNoSolution = false;
  this->flagSystemProvenToHaveSolution = false;
  this->flagSystemSolvedOverBaseField = false;
  this->flagUsingAlgebraicClosure = false;
  this->flagNeedAlgebraicClosure = false;
  this->flagUseSmallImpliedSubstitutionsOnly = false;
  this->recursionSystemRoot = nullptr;
  this->ramMemoryReport = nullptr;
  this->ramMemoryComputer.owner = this;
}

template <class Coefficient>
GroebnerBasisComputation<Coefficient>::GroebnerBasisComputation() {
  this->numberOfIntermediateRemainders = 0;
  this->computationLimits.maximumPolynomialDivisions = 10000;
  this->flagDoLogDivision = false;
  this->flagStoreQuotients = false;
  this->flagFoundNewBasisElements = false;
  this->numberOfSymmetricDifferenceRounds = 0;
  this->flagDoProgressReport = true;
  this->pseudoRandomIndexSeed = 0;
  this->randomMovePeriod = 0;
  this->randomMoveCounter = 0;
  this->totalRandomMoves = 0;
  this->flagGeneratedAllSymmetricDifferenceCandidates = true;
  this->maximumBasisCandidates = 20000;
  this->ramUseExternal = nullptr;
  this->ticksSinceLastRAMMEmoryCheck = 0;
  this->ticksPerRAMMemoryCheck = 500;
  this->polynomialOrder.monomialOrder = MonomialPolynomial::orderDefault();
}

template <class Coefficient>
std::string GroebnerBasisElement<Coefficient>::toString(
  FormatExpressions* format
) const {
  std::stringstream out;
  out
  << "[["
  << this->leadingMonomial.toString(format)
  << "]] "
  << this->element.toString(format);
  return out.str();
}

template <class Coefficient>
std::string GroebnerBasisElement<Coefficient>::toStringShort(
  FormatExpressions* format
) const {
  std::stringstream out;
  out
  << "[["
  << this->leadingMonomial.toString(format)
  << "]] "
  << this->element.toStringIfShort(format);
  return out.str();
}

template <class Coefficient>
void GroebnerBasisComputation<Coefficient>::addBasisElementNoReduction(
  const Polynomial<Coefficient>& input
) {
  STACK_TRACE("GroebnerBasisComputation::addBasisElementNoReduction");
  if (this->polynomialOrder.monomialOrder.leftGreaterThanRight == nullptr) {
    global.fatal << "Uninitialized monomial order. " << global.fatal;
  }
  if (input.isEqualToZero()) {
    return;
  }
  this->basis.setSize(this->basis.size + 1);
  GroebnerBasisElement<Coefficient>& last = *this->basis.lastObject();
  last.element = input;
  last.element.getIndexLeadingMonomial(
    &last.leadingMonomial,
    &last.leadingCoefficient,
    &this->polynomialOrder.monomialOrder
  );
}

template <class Coefficient>
void GroebnerBasisComputation<Coefficient>::initializeForGroebnerComputation(
) {
  STACK_TRACE("GroebnerBasisComputation::initializeForGroebnerComputation");
  this->basisCandidates.setSize(0);
  this->basis.setSize(0);
  this->computationLimits.resetCounts();
}

template <class Coefficient>
void GroebnerBasisComputation<Coefficient>::checkConsistency() {}

template <class Coefficient>
void PolynomialSystem<Coefficient>::
getSubstitutionFromPartialSolutionSerreLikeSystem(
  PolynomialSubstitution<Coefficient>& outputSubstitution
) {
  STACK_TRACE(
    "PolynomialSystem::getSubstitutionFromPartialSolutionSerreLikeSystem"
  );
  outputSubstitution.makeIdentitySubstitution(
    this->systemSolution.size, this->sampleCoefficient.one()
  );
  for (int i = 0; i < this->solutionsFound.cardinalitySelection; i ++) {
    outputSubstitution[this->solutionsFound.elements[i]] =
    this->systemSolution[this->solutionsFound.elements[i]];
  }
}

template < >
bool PolynomialSystem<AlgebraicNumber>::getOneVariablePolynomialSolution(
  const Polynomial<AlgebraicNumber>& polynomial,
  AlgebraicNumber& outputSolution
);

template <class Coefficient>
bool PolynomialSystem<Coefficient>::getOneVariablePolynomialSolution(
  const Polynomial<Coefficient>& polynomial, Coefficient& outputSolution
) {
  STACK_TRACE("PolynomialSystem::getOneVariablePolynomialSolution");
  int variableIndex = 0;
  if (!polynomial.isOneVariablePolynomial(&variableIndex)) {
    return false;
  }
  if (!polynomial.totalDegree().isEqualToOne()) {
    if (polynomial.size() > 1) {
      // We have a polynomial equation of degree larger than 1.
      // Unless the polynomial factors over the base field
      // - for which we do not check here -
      // we need to try solving this system
      // using the algebraic closure.
      this->flagNeedAlgebraicClosure = true;
    }
    return false;
  }
  const Coefficient leadingCoefficient =
  polynomial.getCoefficientOf(MonomialPolynomial(variableIndex));
  // For modular computations, the modulus of the zero is not known and must
  // be extracted from the leading coefficient.
  const Coefficient sampleZero = leadingCoefficient.zero();
  outputSolution = (
    polynomial.constantTerm(leadingCoefficient.zero()) / leadingCoefficient
  );
  outputSolution.negate();
  return true;
}

template <class Coefficient>
bool PolynomialSystem<Coefficient>::leftIsBetterSubstitutionThanRight(
  const Polynomial<Coefficient>& left, const Polynomial<Coefficient>& right
) {
  STACK_TRACE("PolynomialSystem::leftIsBetterSubstitutionThanRight");
  Rational leftDegree = left.totalDegree();
  Rational rightDegree = right.totalDegree();
  if (leftDegree > rightDegree) {
    return false;
  }
  if (rightDegree > leftDegree) {
    return true;
  }
  return left.size() < right.size();
}

template <class Coefficient>
bool PolynomialSystem<Coefficient>::isImpliedLinearSubstitution(
  const Polynomial<Coefficient>& inputPolynomial,
  PolynomialSubstitution<Coefficient>& outputSubstitution,
  Polynomial<Coefficient>& outputPolynomial
) const {
  STACK_TRACE("PolynomialSystem::isImpliedLinearSubstitution");
  int numberOfVariables = this->systemSolution.size;
  MonomialPolynomial monomial;
  Coefficient coefficient;
  Polynomial<Coefficient> workingPolynomial = inputPolynomial;
  for (int j = 0; j < numberOfVariables; j ++) {
    monomial.makeEi(j, 1, numberOfVariables);
    int indexOfMonomial = workingPolynomial.monomials.getIndex(monomial);
    if (indexOfMonomial == - 1) {
      continue;
    }
    coefficient = workingPolynomial.coefficients[indexOfMonomial];
    workingPolynomial.subtractMonomial(monomial, coefficient);
    bool isGood = true;
    for (int k = 0; k < workingPolynomial.size(); k ++) {
      if (!(workingPolynomial[k](j) == 0)) {
        isGood = false;
        workingPolynomial.addMonomial(monomial, coefficient);
        break;
      }
    }
    if (!isGood) {
      continue;
    }
    outputSubstitution.makeIdentitySubstitution(
      numberOfVariables, this->sampleCoefficient.one()
    );
    outputSubstitution[j] = workingPolynomial;
    outputPolynomial = workingPolynomial;
    coefficient *= - 1;
    outputSubstitution[j] /= coefficient;
    return true;
  }
  return false;
}

template <class Coefficient>
bool PolynomialSystem<Coefficient>::isSolutionToPolynomialInOneVariable(
  Polynomial<Coefficient>& polynomial,
  PolynomialSubstitution<Coefficient>& outputSubstitution
) {
  STACK_TRACE("PolynomialSystem::isSolutionToPolynomialInOneVariable");
  int oneVariableIndex = 0;
  if (!polynomial.isOneVariableNonConstantPolynomial(&oneVariableIndex)) {
    return false;
  }
  Coefficient coefficient;
  int numberOfVariables = this->systemSolution.size;
  Polynomial<Coefficient> polynomialCopy = polynomial;
  if (!this->getOneVariablePolynomialSolution(polynomial, coefficient)) {
    return false;
  }
  outputSubstitution.makeIdentitySubstitution(
    numberOfVariables, this->sampleCoefficient.one()
  );
  outputSubstitution[oneVariableIndex].makeConstant(coefficient);
  // check our work:
  polynomial.substitute(outputSubstitution, this->sampleCoefficient.one());
  if (!polynomial.isEqualToZero()) {
    global.fatal
    << "I was solving the polynomial equation "
    << polynomialCopy.toString()
    << ", which resulted in the substitution "
    << outputSubstitution.toString()
    << ". However, after carrying out the "
    << "substitution in the polynomial, I got "
    << polynomial.toString()
    << ". "
    << global.fatal;
  }
  return true;
}

template <class Coefficient>
bool PolynomialSystem<Coefficient>::hasImpliedSubstitutions(
  List<Polynomial<Coefficient> >& inputSystem,
  PolynomialSubstitution<Coefficient>& outputSubstitution
) {
  STACK_TRACE("PolynomialSystem::hasImpliedSubstitutions");
  for (const Polynomial<Coefficient>& current : inputSystem) {
    if (current.isConstant() && !current.isEqualToZero()) {
      // Contradictory system.
      return false;
    }
  }
  Polynomial<Coefficient> polynomial;
  for (const Polynomial<Coefficient>& current : inputSystem) {
    polynomial = current;
    if (
      this->isSolutionToPolynomialInOneVariable(
        polynomial, outputSubstitution
      )
    ) {
      return true;
    }
  }
  PolynomialSubstitution<Coefficient> bestSubstitution;
  PolynomialSubstitution<Coefficient> candidateSubstitution;
  Polynomial<Coefficient> bestPolynomial;
  Polynomial<Coefficient> candidatePolynomial;
  bool found = false;
  for (const Polynomial<Coefficient>& current : inputSystem) {
    if (
      !this->isImpliedLinearSubstitution(
        current, candidateSubstitution, candidatePolynomial
      )
    ) {
      continue;
    }
    if (!found) {
      found = true;
      bestSubstitution = candidateSubstitution;
      bestPolynomial = candidatePolynomial;
    }
    if (
      this->leftIsBetterSubstitutionThanRight(
        candidatePolynomial, bestPolynomial
      )
    ) {
      bestSubstitution = candidateSubstitution;
      bestPolynomial = candidatePolynomial;
    }
  }
  if (!found) {
    return false;
  }
  if (
    this->flagUseSmallImpliedSubstitutionsOnly &&
    bestPolynomial.totalDegree() > 2
  ) {
    return false;
  }
  outputSubstitution = bestSubstitution;
  return true;
}

template <class Coefficient>
int GroebnerBasisComputation<Coefficient>::
getNumberOfEquationsThatWouldBeLinearIfISubstitutedVariable(
  int variableIndex, List<Polynomial<Coefficient> >& input
) {
  int result = 0;
  for (int i = 0; i < input.size; i ++) {
    Rational degreeExcludingVariable = 0;
    for (int j = 0; j < input[i].size(); j ++) {
      degreeExcludingVariable =
      MathRoutines::maximum(
        input[i][j].totalDegree() - input[i][j](variableIndex),
        degreeExcludingVariable
      );
    }
    if (degreeExcludingVariable < 2) {
      result ++;
    }
  }
  return result;
}

template <class Coefficient>
int PolynomialSystem<Coefficient>::getPreferredSerreSystemSubstitutionIndex(
  List<Polynomial<Coefficient> >& inputSystem
) {
  STACK_TRACE("PolynomialSystem::getPreferredSerreSystemSubstitutionIndex");
  Selection variableSelection;
  this->getVariablesToSolveFor(inputSystem, variableSelection);
  if (variableSelection.cardinalitySelection == 0) {
    return - 1;
  }
  int championIndex = variableSelection.elements[0];
  int championImprovement =
  GroebnerBasisComputation<Coefficient>::
  getNumberOfEquationsThatWouldBeLinearIfISubstitutedVariable(
    championIndex, inputSystem
  );
  for (int i = 1; i < variableSelection.cardinalitySelection; i ++) {
    int candidateIndex = variableSelection.elements[i];
    int candidateImprovement =
    GroebnerBasisComputation<Coefficient>::
    getNumberOfEquationsThatWouldBeLinearIfISubstitutedVariable(
      candidateIndex, inputSystem
    );
    if (candidateImprovement <= championImprovement) {
      continue;
    }
    championIndex = candidateIndex;
    championImprovement = candidateImprovement;
  }
  return
  this->substitutionsProvider.preferredVariableForArbitrarySubstitutionProvider
  (variableSelection, championIndex);
}

template <class Coefficient>
void PolynomialSystem<Coefficient>::backSubstituteIntoSinglePolynomial(
  Polynomial<Coefficient>& toBeSubstitutedIn,
  int index,
  PolynomialSubstitution<Coefficient>& finalSubstitution
) {
  STACK_TRACE("PolynomialSystem::backSubstituteIntoSinglePolynomial");
  Polynomial<Coefficient> polynomial;
  polynomial.makeMonomial(index, 1, this->sampleCoefficient.one());
  if (toBeSubstitutedIn == polynomial) {
    return;
  }
  toBeSubstitutedIn.substitute(
    finalSubstitution, this->sampleCoefficient.one()
  );
  bool changed = false;
  for (const MonomialPolynomial& monomial : toBeSubstitutedIn.monomials) {
    for (int j = 0; j < monomial.minimalNumberOfVariables(); j ++) {
      if (monomial(j) == 0) {
        continue;
      }
      if (!this->solutionsFound.selected[j]) {
        this->setSerreLikeSolutionIndex(j, this->sampleCoefficient.zero());
      } else if (this->systemSolution[j] != this->sampleCoefficient.zero()) {
        global.fatal
        << "Variable index "
        << j + 1
        << " is supposed to be a free parameter, "
        << "i.e., be set to zero, but "
        << "instead it has a non-zero value. "
        << global.fatal;
      }
      finalSubstitution[j] = this->sampleCoefficient.zero();
      changed = true;
    }
  }
  if (changed) {
    toBeSubstitutedIn.substitute(
      finalSubstitution, this->sampleCoefficient.one()
    );
  }
  Coefficient mustBeConstant = this->sampleCoefficient.zero();
  if (!toBeSubstitutedIn.isConstant(&mustBeConstant)) {
    global.fatal
    << "After carrying all implied substitutions "
    << "the polynomial is not a constant, rather equals "
    << toBeSubstitutedIn.toString()
    << ". "
    << global.fatal;
  }
  finalSubstitution[index] = mustBeConstant;
  this->setSerreLikeSolutionIndex(index, mustBeConstant);
}

template <class Coefficient>
void PolynomialSystem<Coefficient>::backSubstituteIntoPolynomialSystem(
  List<PolynomialSubstitution<Coefficient> >& impliedSubstitutions
) {
  STACK_TRACE("PolynomialSystem::backSubstituteIntoPolynomialSystem");
  PolynomialSubstitution<Coefficient> finalSubstitution;
  this->getSubstitutionFromPartialSolutionSerreLikeSystem(finalSubstitution);
  for (int i = impliedSubstitutions.size - 1; i >= 0; i --) {
    for (int j = 0; j < impliedSubstitutions[i].size; j ++) {
      this->backSubstituteIntoSinglePolynomial(
        impliedSubstitutions[i][j], j, finalSubstitution
      );
    }
  }
}

template <class Coefficient>
int PolynomialSystem<Coefficient>::getNumberOfVariablesToSolveFor(
  const List<Polynomial<Coefficient> >& input
) {
  Selection selection;
  PolynomialSystem<Coefficient>::getVariablesToSolveFor(input, selection);
  return selection.cardinalitySelection;
}

template <class Coefficient>
void PolynomialSystem<Coefficient>::getVariablesToSolveFor(
  const List<Polynomial<Coefficient> >& input, Selection& output
) {
  STACK_TRACE("PolynomialSystem::getVariablesToSolveFor");
  int numberOfVariables = 0;
  for (int i = 0; i < input.size; i ++) {
    numberOfVariables =
    MathRoutines::maximum(
      numberOfVariables, input[i].minimalNumberOfVariables()
    );
  }
  output.initialize(numberOfVariables);
  for (
    int i = 0; i < input.size &&
    output.cardinalitySelection < output.numberOfElements; i ++
  ) {
    for (
      int j = 0; j < input[i].size() &&
      output.cardinalitySelection < output.numberOfElements; j ++
    ) {
      for (
        int k = 0; k < input[i][j].minimalNumberOfVariables() &&
        output.cardinalitySelection < output.numberOfElements; k ++
      ) {
        if (input[i][j](k) != 0) {
          output.addSelectionAppendNewIndex(k);
        }
      }
    }
  }
  output.computeIndicesFromSelection();
}

template <class Coefficient>
bool PolynomialSystem<Coefficient>::isContradictoryReducedSystem(
  const List<Polynomial<Coefficient> >& input
) {
  if (input.size == 1) {
    if (input[0].isConstant()) {
      return true;
    }
  }
  return false;
}

template <class Coefficient>
bool PolynomialSystem<Coefficient>::isSolvedSystem(
  const List<Polynomial<Coefficient> >& input
) {
  for (const Polynomial<Coefficient>& equation : input) {
    if (!equation.isEqualToZero()) {
      return false;
    }
  }
  return true;
}

template <class Coefficient>
void PolynomialSystem<Coefficient>::polynomialSystemSolutionSimplificationPhase
(List<Polynomial<Coefficient> >& inputOutputSystem) {
  STACK_TRACE(
    "PolynomialSystem::polynomialSystemSolutionSimplificationPhase"
  );
  ProgressReport report1;
  ProgressReport report2;
  ProgressReport report3;
  if (this->groebner.flagDoProgressReport) {
    std::stringstream reportStream;
    reportStream
    << "Reducing input system without use of heuristics with limits: "
    << this->groebner.computationLimits.toString();
;
    report1.report(reportStream.str());
    this->reportRAMUsage();
  }
  this->impliedSubstitutions.setSize(0);
  this->impliedSubstitutions.reserve(inputOutputSystem.size);
  while (
    this->oneSimplificationStepReturnTrueIfMoreSimplificationNeeded(
      inputOutputSystem, report2, report3
    )
  ) {
    this->reportRAMUsage();
  }
}

template <class Coefficient>
bool PolynomialSystem<Coefficient>::
gaussianEliminationReturnFalseIfSystemIsContradictory(
  List<Polynomial<Coefficient> >& inputOutputSystem
) {
  STACK_TRACE(
    "PolynomialSystem::gaussianEliminationReturnFalseIfSystemIsContradictory"
  );
  Polynomial<Coefficient>::gaussianEliminationByRows(
    inputOutputSystem,
    nullptr,
    nullptr,
    nullptr,
    &this->groebner.computationLimits.numberMonomialOperations
  );
  for (const Polynomial<Coefficient>& polynomial : inputOutputSystem) {
    if (polynomial.isConstant() && !polynomial.isEqualToZero()) {
      this->flagSystemProvenToHaveNoSolution = true;
      return false;
    }
  }
  return true;
}

template <class Coefficient>
bool PolynomialSystem<Coefficient>::
isTwoMonomialPolynomialWithSimpleCoefficients(
  const Polynomial<Coefficient>& relation
) const {
  if (relation.size() != 2) {
    return false;
  }
  Coefficient one;
  one = this->sampleCoefficient.one();
  Coefficient minusOne = one;
  minusOne.negate();
  for (const Coefficient& coefficient : relation.coefficients) {
    if (coefficient != one && coefficient != minusOne) {
      return false;
    }
  }
  return true;
}

template <class Coefficient>
bool PolynomialSystem<Coefficient>::isAGoodRelation(
  const Polynomial<Coefficient>& relation
) const {
  if (relation.isLinear()) {
    return true;
  }
  if (relation.size() == 1) {
    return true;
  }
  PolynomialSubstitution<Coefficient> unusedSubstitution;
  Polynomial<Coefficient> unused;
  if (this->isImpliedLinearSubstitution(relation, unusedSubstitution, unused)) {
    return true;
  }
  if (this->isTwoMonomialPolynomialWithSimpleCoefficients(relation)) {
    return true;
  }
  return false;
}

template <class Coefficient>
bool PolynomialSystem<Coefficient>::
oneSimplificationStepReturnTrueIfMoreSimplificationNeeded(
  List<Polynomial<Coefficient> >& inputOutputSystem,
  ProgressReport& simplificationProgressReport,
  ProgressReport& substitutionsProgressReport
) {
  STACK_TRACE(
    "PolynomialSystem::"
    "oneSimplificationStepReturnTrueIfMoreSimplificationNeeded"
  );
  this->groebner.computationLimits.numberPolynomialDivisions = 0;
  if (
    !this->gaussianEliminationReturnFalseIfSystemIsContradictory(
      inputOutputSystem
    )
  ) {
    return false;
  }
  if (
    this->findAndApplyImpliedSubstitutions(
      inputOutputSystem, substitutionsProgressReport
    )
  ) {
    return true;
  }
  List<Polynomial<Coefficient> > systemBeforeTransformation =
  inputOutputSystem;
  bool success = this->groebner.transformToReducedBasis(inputOutputSystem);
  this->appendSingleMonomialEquations(
    inputOutputSystem, this->monomialsEvaluatingToZero
  );
  if (
    this->findAndApplyImpliedSubstitutions(
      inputOutputSystem, substitutionsProgressReport
    )
  ) {
    return true;
  }
  if (this->groebner.flagDoProgressReport) {
    std::stringstream reportStream;
    reportStream << "Attempting to transform system to a groebner basis... ";
    simplificationProgressReport.report(reportStream.str());
  }
  if (success && inputOutputSystem.size > 0) {
    this->groebner.computationLimits.numberPolynomialDivisions = 0;
    success =
    this->groebner.transformToReducedGroebnerBasis(inputOutputSystem, false);
    this->appendSingleMonomialEquations(
      inputOutputSystem, this->monomialsEvaluatingToZero
    );
  }
  if (!success) {
    // The system is too large; we ran out of computational budget.
    // Let's keep the best intermediately generated equations.
    HashedList<Polynomial<Coefficient> > oldSystemWithExtension;
    oldSystemWithExtension = systemBeforeTransformation;
    for (Polynomial<Coefficient>& polynomial : inputOutputSystem) {
      if (this->isAGoodRelation(polynomial)) {
        oldSystemWithExtension.addOnTopNoRepetition(polynomial);
      }
    }
    inputOutputSystem = oldSystemWithExtension;
  }
  if (
    this->findAndApplyImpliedSubstitutions(
      inputOutputSystem, substitutionsProgressReport
    )
  ) {
    return true;
  }
  if (this->groebner.flagDoProgressReport) {
    std::stringstream reportStream;
    reportStream << "Transforming system to a groebner basis... ";
    if (success) {
      reportStream
      << "done, basis has "
      << inputOutputSystem.size
      << " elements. ";
    } else {
      reportStream
      << "not successful: computation is too large. "
      << "In the process I transformed the "
      << "starting system to one with "
      << inputOutputSystem.size
      << " elements.";
    }
    simplificationProgressReport.report(reportStream.str());
  }
  this->numberOfSerreSystemComputations +=
  this->groebner.computationLimits.numberPolynomialDivisions;
  if (success) {
    if (this->isContradictoryReducedSystem(inputOutputSystem)) {
      this->flagSystemProvenToHaveNoSolution = true;
      this->flagSystemSolvedOverBaseField = false;
      this->flagSystemProvenToHaveSolution = false;
      return false;
    }
    this->flagSystemProvenToHaveSolution = true;
    if (inputOutputSystem.size == 0) {
      this->flagSystemProvenToHaveNoSolution = false;
      this->flagSystemSolvedOverBaseField = true;
      this->backSubstituteIntoPolynomialSystem(this->impliedSubstitutions);
      return false;
    }
  }
  return false;
}

template <class Coefficient>
bool PolynomialSystem<Coefficient>::findAndApplyImpliedSubstitutions(
  List<Polynomial<Coefficient> >& inputSystem, ProgressReport& progressReport
) {
  STACK_TRACE("PolynomialSystem::findAndApplyImpliedSubstitutions");
  PolynomialSubstitution<Coefficient> substitution;
  bool changed = this->hasImpliedSubstitutions(inputSystem, substitution);
  if (!changed) {
    // We did not find implied substitutions.
    // Do not continue.
    return false;
  }
  // We found implied substitutions, so we can reduce the number of variables.
  // Let's do some more computation.
  if (this->groebner.flagDoProgressReport) {
    std::stringstream reportStream;
    reportStream
    << "Found implied substitutions.<br>"
    << this->toStringImpliedSubstitutions();
    progressReport.report(reportStream.str());
  }
  this->impliedSubstitutions.addOnTop(substitution);
  for (int i = 0; i < inputSystem.size; i ++) {
    inputSystem[i].substitute(substitution, this->sampleCoefficient.one());
  }
  return true;
}

template <class Coefficient>
bool PolynomialSystem<Coefficient>::shouldReport() {
  return this->groebner.flagDoProgressReport;
}

template <class Coefficient>
FormatExpressions&PolynomialSystem<Coefficient>::format() {
  return this->groebner.format;
}

template <class Coefficient>
std::string PolynomialSystem<Coefficient>::toStringSystemSolutionStatus() const {
  std::stringstream out;
  if (this->flagSystemProvenToHaveNoSolution) {
    out << "<br>The system does not have a solution. ";
  } else if (this->flagSystemProvenToHaveSolution) {
    out << "<br>System proven to have solution. ";
  } else {
    out << "<br>The system was neither solved nor proved contradictory. ";
  }
  if (!this->flagSystemProvenToHaveNoSolution) {
    if (this->flagSystemSolvedOverBaseField) {
      out << "<br>One solution follows. " << this->toStringSerreLikeSolution();
    } else {
      out
      << "However, I was unable to find a solution. "
      << "My heuristics are not good enough.";
    }
  }
  return out.str();
}

template <class Coefficient>
std::string PolynomialSystem<Coefficient>::toStringImpliedSubstitutions() {
  STACK_TRACE("PolynomialSystem::toStringImpliedSubstitutions");
  if (this->impliedSubstitutions.size == 0) {
    return "";
  }
  std::stringstream out;
  out << "Implied substitutions: ";
  for (int i = 0; i < this->impliedSubstitutions.size; i ++) {
    for (int j = 0; j < this->impliedSubstitutions[i].size; j ++) {
      int letterIndex = - 1;
      if (
        this->impliedSubstitutions[i][j].isOneLetterFirstDegree(&letterIndex)
      ) {
        if (letterIndex == j) {
          continue;
        }
      }
      out
      << "<br>"
      << (MonomialPolynomial(j)).toString(&this->format())
      << "="
      << this->impliedSubstitutions[i][j].toString(&this->format())
      << "; ";
    }
  }
  return out.str();
}

template <class Coefficient>
void PolynomialSystem<Coefficient>::initializeForSystemSolution() {
  STACK_TRACE("PolynomialSystem::initializeForSystemSolution");
  this->groebner.initializeForGroebnerComputation();
  this->impliedSubstitutions.setSize(0);
  this->flagSystemProvenToHaveNoSolution = false;
  this->flagSystemSolvedOverBaseField = false;
  this->flagSystemProvenToHaveSolution = false;
}

template <class Coefficient>
void PolynomialSystem<Coefficient>::setUpRecursiveComputation(
  PolynomialSystem<Coefficient>& toBeModified
) {
  STACK_TRACE("PolynomialSystem::setUpRecursiveComputation");
  toBeModified.initializeForSystemSolution();
  toBeModified.recursionCounterSerreLikeSystem =
  this->recursionCounterSerreLikeSystem;
  toBeModified.systemSolution = this->systemSolution;
  toBeModified.solutionsFound = this->solutionsFound;
  toBeModified.flagUseMonomialBranchingOptimization =
  this->flagUseMonomialBranchingOptimization;
  toBeModified.flagUsingAlgebraicClosure = this->flagUsingAlgebraicClosure;
  toBeModified.algebraicClosure = this->algebraicClosure;
  PolynomialComputationLimits& limitsToBeModified =
  toBeModified.groebner.computationLimits;
  PolynomialComputationLimits& currentLimits =
  this->groebner.computationLimits;
  limitsToBeModified.copyMaximumsFrom(currentLimits);
  toBeModified.groebner.format = this->groebner.format;
  toBeModified.groebner.polynomialOrder = this->groebner.polynomialOrder;
  toBeModified.substitutionsProvider = this->substitutionsProvider;
  toBeModified.sampleCoefficient = this->sampleCoefficient;
  toBeModified.flagNeedAlgebraicClosure = false;
  toBeModified.recursionSystemRoot = this->recursionSystemRoot;
}

template <class Coefficient>
void PolynomialSystem<Coefficient>::processPossiblySolvedSubcase(
  PolynomialSystem<Coefficient>& potentiallySolvedCase
) {
  STACK_TRACE("PolynomialSystem::processPossiblySolvedSubcase");
  if (potentiallySolvedCase.flagSystemSolvedOverBaseField) {
    potentiallySolvedCase.numberOfSerreSystemComputations =
    this->numberOfSerreSystemComputations;
    this->solutionsFound = potentiallySolvedCase.solutionsFound;
    this->systemSolution = potentiallySolvedCase.systemSolution;
    this->flagSystemProvenToHaveNoSolution =
    potentiallySolvedCase.flagSystemProvenToHaveNoSolution;
    this->flagSystemProvenToHaveSolution =
    potentiallySolvedCase.flagSystemProvenToHaveSolution;
    this->flagSystemSolvedOverBaseField =
    potentiallySolvedCase.flagSystemSolvedOverBaseField;
    this->backSubstituteIntoPolynomialSystem(this->impliedSubstitutions);
  }
  if (potentiallySolvedCase.flagSystemProvenToHaveSolution) {
    this->flagSystemProvenToHaveSolution = true;
  }
  if (
    !potentiallySolvedCase.flagSystemProvenToHaveNoSolution &&
    potentiallySolvedCase.flagNeedAlgebraicClosure
  ) {
    this->flagNeedAlgebraicClosure = true;
  }
}

template <class Coefficient>
void PolynomialSystem<Coefficient>::trySettingValueToVariable(
  List<Polynomial<Coefficient> >& inputSystem,
  const Coefficient& aValueToTryOnPreferredVariable
) {
  STACK_TRACE("PolynomialSystem::trySettingValueToVariable");
  ProgressReport report1;
  PolynomialSystem<Coefficient>& heuristicAttempt =
  this->computationUsedInRecursiveCalls.getElement();
  this->setUpRecursiveComputation(heuristicAttempt);
  int variableIndex =
  this->getPreferredSerreSystemSubstitutionIndex(inputSystem);
  if (variableIndex == - 1) {
    global.fatal
    << "Preferred substitution variable index is - 1. "
    << "Input system in calculator-input format: <br>"
    << this->toStringCalculatorInputFromSystem(inputSystem)
    << "<br>"
    << global.fatal;
  }
  PolynomialSubstitution<Coefficient> substitution;
  substitution.makeIdentitySubstitution(
    this->systemSolution.size, this->sampleCoefficient.one()
  );
  // Must be initialized when Coefficient == ElementZmodP,
  // where the modulus is not known at compile time.
  // In other words, whenever the base element belongs to a
  // dynamically constructed ring/field, we need
  // the initialization below.
  Coefficient converter = this->sampleCoefficient;
  converter = aValueToTryOnPreferredVariable;
  substitution[variableIndex] = converter;
  if (this->groebner.flagDoProgressReport) {
    std::stringstream out;
    MonomialPolynomial monomial(variableIndex);
    out
    << this->toStringImpliedSubstitutions()
    << "<br>Attempting an arbitrary substitution:<br>"
    << monomial.toString(&this->format())
    << "="
    << aValueToTryOnPreferredVariable
    << ";";
    report1.report(out.str());
  }
  heuristicAttempt.setSerreLikeSolutionIndex(
    variableIndex, aValueToTryOnPreferredVariable
  );
  for (int i = 0; i < inputSystem.size; i ++) {
    inputSystem[i].substitute(substitution, this->sampleCoefficient.one());
  }
  heuristicAttempt.solveSerreLikeSystemRecursively(inputSystem);
  this->numberOfSerreSystemComputations +=
  heuristicAttempt.numberOfSerreSystemComputations;
  this->processPossiblySolvedSubcase(heuristicAttempt);
}

template <class Coefficient>
void PolynomialSystem<Coefficient>::appendSingleMonomialEquations(
  const List<Polynomial<Coefficient> >& inputSystem,
  HashedList<MonomialPolynomial>& outputMonomials
) {
  STACK_TRACE("PolynomialSystem::appendSingleMonomialEquations");
  for (const Polynomial<Coefficient>& polynomial : inputSystem) {
    if (polynomial.size() != 1) {
      continue;
    }
    this->appendSingleMonomial(polynomial.monomials[0], outputMonomials);
  }
}

template <class Coefficient>
void PolynomialSystem<Coefficient>::appendSingleMonomial(
  const MonomialPolynomial& inputMonomial,
  HashedList<MonomialPolynomial>& outputMonomials
) {
  STACK_TRACE("PolynomialSystem::appendSingleMonomial");
  MonomialPolynomial monomialWithEachVariableOfDegreeOne;
  for (int i = 0; i < inputMonomial.minimalNumberOfVariables(); i ++) {
    if (inputMonomial(i) <= 0) {
      continue;
    }
    monomialWithEachVariableOfDegreeOne.setVariable(i, 1);
  }
  outputMonomials.addOnTopNoRepetition(monomialWithEachVariableOfDegreeOne);
}

template <class Coefficient>
MonomialPolynomial PolynomialSystem<Coefficient>::
selectMonomialWithLeastNumberOfVariables(
  const HashedList<MonomialPolynomial>& monomialsKnownToBeZero
) {
  STACK_TRACE(
    "PolynomialSystem::"
    "selectMonomialWithLeastNumberOfVariables"
  );
  MonomialPolynomial result = monomialsKnownToBeZero[0];
  int currentNumberNonZeroMonomialEntries = result.numberOfNonZeroDegrees();
  for (const MonomialPolynomial& monomial : monomialsKnownToBeZero) {
    int incoming = monomial.numberOfNonZeroDegrees();
    if (incoming < currentNumberNonZeroMonomialEntries) {
      result = monomial;
      currentNumberNonZeroMonomialEntries = incoming;
    }
  }
  return result;
}

template <class Coefficient>
void PolynomialSystem<Coefficient>::solveWhenSystemHasSingleMonomials(
  List<Polynomial<Coefficient> >& inputOutputSystem,
  const HashedList<MonomialPolynomial>& singleMonomials
) {
  STACK_TRACE("PolynomialSystem::solveWhenSystemHasSingleMonomials");
  ProgressReport report1;
  List<Polynomial<Coefficient> > inputSystemCopy = inputOutputSystem;
  bool allProvenToHaveNoSolution = true;
  MonomialPolynomial monomial =
  this->selectMonomialWithLeastNumberOfVariables(singleMonomials);
  if (monomial.isConstant()) {
    // We have an equation of the form 1=0.
    this->flagSystemProvenToHaveNoSolution = true;
    return;
  }
  std::stringstream caseSummary;
  caseSummary
  << "The system has "
  << singleMonomials.size
  << " single monomials,"
  << "<br>"
  << " of which we selected: "
  << monomial.toString(&this->format())
  << " = 0. ";
  for (int i = 0; i < monomial.minimalNumberOfVariables(); i ++) {
    if (monomial(i) == 0) {
      continue;
    }
    if (
      this->solutionsFound.contains(i) &&
      !this->systemSolution[i].isEqualToZero()
    ) {
      // x_i was already found not to be zero; skip.
      continue;
    }
    MonomialPolynomial singleVariableMonoimal(i);
    if (this->shouldReport()) {
      std::stringstream out;
      out
      << caseSummary.str()
      << "<br>Trying case:<br>"
      << singleVariableMonoimal.toString(&this->format())
      << "= 0;";
      report1.report(out.str());
    }
    PolynomialSubstitution<Coefficient> substitution;
    substitution.makeIdentitySubstitution(
      this->systemSolution.size, this->sampleCoefficient.one()
    );
    substitution[i] = this->sampleCoefficient.zero();
    PolynomialSystem<Coefficient>& oneCase =
    this->computationUsedInRecursiveCalls.getElement();
    this->setUpRecursiveComputation(oneCase);
    oneCase.setSerreLikeSolutionIndex(i, this->sampleCoefficient.zero());
    inputOutputSystem = inputSystemCopy;
    for (int j = 0; j < inputOutputSystem.size; j ++) {
      inputOutputSystem[j].substitute(
        substitution, this->sampleCoefficient.one()
      );
    }
    oneCase.solveSerreLikeSystemRecursively(inputOutputSystem);
    this->processPossiblySolvedSubcase(oneCase);
    if (!oneCase.flagSystemProvenToHaveNoSolution) {
      allProvenToHaveNoSolution = false;
    }
    if (this->flagSystemSolvedOverBaseField) {
      return;
    }
    caseSummary
    << "<br> "
    << "The case of "
    << singleVariableMonoimal.toString(&this->format())
    << "= 0; yields: "
    << oneCase.toStringSystemSolutionStatus();
  }
  if (allProvenToHaveNoSolution) {
    this->flagSystemProvenToHaveNoSolution = true;
  }
}

template <class Coefficient>
void PolynomialSystem<Coefficient>::maybeAppendRelevantMonomialEquation(
  const MonomialPolynomial& monomial, const Selection& allowedIndices
) {
  for (int i = 0; i < monomial.minimalNumberOfVariables(); i ++) {
    if (monomial(i) == 0) {
      continue;
    }
    if (!allowedIndices.contains(i)) {
      return;
    }
  }
  this->monomialsEvaluatingToZeroNonIdentically.addOnTop(monomial);
}

template <class Coefficient>
void PolynomialSystem<Coefficient>::computeAvailableIndicesOfPossibleZeros(
  const List<Polynomial<Coefficient> >& inputSystem, Selection& output
) {
  STACK_TRACE("PolynomialSystem::computeAvailableIndicesOfPossibleZeros");
  output.initialize(this->numberOfVariables());
  for (int i = 0; i < this->numberOfVariables(); i ++) {
    if (!this->solutionsFound.selected[i]) {
      output.addSelectionAppendNewIndex(i);
      continue;
    }
    // We know that x_i is solved for.
    if (this->systemSolution[i].isEqualToZero()) {
      // We know that x_i != 0.
      // Therefore a monomial that is a multiple of x_i
      // evaluates to zero identically.
      continue;
    }
    // x_i is solved for but is not equal to zero.
    output.addSelectionAppendNewIndex(i);
  }
  for (int i = 0; i < this->numberOfVariables(); i ++) {
    bool found = false;
    for (const Polynomial<Coefficient>& polynomial : inputSystem) {
      if (polynomial.hasVariableIndex(i)) {
        found = true;
        break;
      }
    }
    if (!found) {
      output.removeSelection(i);
    }
  }
}

template <class Coefficient>
bool PolynomialSystem<Coefficient>::maybeSolveWhenSystemHasSingleMonomials(
  List<Polynomial<Coefficient> >& inputSystem
) {
  STACK_TRACE("PolynomialSystem::maybeSolveWhenSystemHasSingleMonomials");
  if (!this->flagUseMonomialBranchingOptimization) {
    return false;
  }
  this->appendSingleMonomialEquations(
    inputSystem, this->monomialsEvaluatingToZero
  );
  if (
    this != this->recursionSystemRoot && this->recursionSystemRoot != nullptr
  ) {
    for (
      MonomialPolynomial& monomial :
      this->recursionSystemRoot->monomialsEvaluatingToZero
    ) {
      this->appendSingleMonomial(monomial, this->monomialsEvaluatingToZero);
    }
  }
  Selection availableIndicesOfPossibleZeros;
  this->computeAvailableIndicesOfPossibleZeros(
    inputSystem, availableIndicesOfPossibleZeros
  );
  for (MonomialPolynomial& monomial : this->monomialsEvaluatingToZero) {
    this->maybeAppendRelevantMonomialEquation(
      monomial, availableIndicesOfPossibleZeros
    );
  }
  if (this->monomialsEvaluatingToZeroNonIdentically.size <= 0) {
    return false;
  }
  this->solveWhenSystemHasSingleMonomials(
    inputSystem, this->monomialsEvaluatingToZeroNonIdentically
  );
  return true;
}

template <class Coefficient>
void PolynomialSystem<Coefficient>::solveSerreLikeSystemRecursively(
  List<Polynomial<Coefficient> >& inputSystem
) {
  STACK_TRACE("PolynomialSystem::solveSerreLikeSystemRecursively");
  RecursionDepthCounter counter(&this->recursionCounterSerreLikeSystem);
  ProgressReport report1;
  ProgressReport report2;
  ProgressReport report3;
  List<Polynomial<Coefficient> > startingSystemNoModifications = inputSystem;
  this->numberOfVariablesToSolveForStart =
  this->getNumberOfVariablesToSolveFor(inputSystem);
  if (this->groebner.flagDoProgressReport) {
    std::stringstream out;
    out
    << "Solving Serre-like polynomial system with "
    << this->numberOfVariablesToSolveForStart
    << " variables at recursion depth: "
    << this->recursionCounterSerreLikeSystem
    << ". ";
    report1.report(out.str());
    this->reportRAMUsage();
  }
  if (
    !this->gaussianEliminationReturnFalseIfSystemIsContradictory(inputSystem)
  ) {
    this->reportRAMUsage();
    return;
  }
  this->gaussianEliminatedSystem = inputSystem;
  this->reportRAMUsage();
  this->appendSingleMonomialEquations(
    inputSystem, this->monomialsEvaluatingToZero
  );
  // The workhorse step that computes Groebner bases:
  this->polynomialSystemSolutionSimplificationPhase(inputSystem);
  if (
    this->flagSystemProvenToHaveNoSolution ||
    this->flagSystemSolvedOverBaseField
  ) {
    return;
  }
  this->numberOfVariablesToSolveForAfterReduction =
  this->getNumberOfVariablesToSolveFor(inputSystem);
  if (this->groebner.flagDoProgressReport) {
    std::stringstream out;
    out
    << "Without using heuristics, I managed to reduce "
    << this->numberOfVariablesToSolveForStart -
    this->numberOfVariablesToSolveForAfterReduction
    << " variables. ";
    if (
      this->numberOfVariablesToSolveForStart -
      this->numberOfVariablesToSolveForAfterReduction !=
      0
    ) {
      out
      << "I did this via the substitutions: "
      << this->toStringImpliedSubstitutions();
    }
    out
    << "<br>Number of remaining variables to solve for: "
    << this->numberOfVariablesToSolveForAfterReduction;
    out
    << "<br>Gaussian-eliminated system summary: "
    << this->toStringPolynomialSystemSummary(this->gaussianEliminatedSystem);
    report2.report(out.str());
    this->reportRAMUsage();
  }
  List<Polynomial<Coefficient> > systemBeforeHeuristics = inputSystem;
  if (this->maybeSolveWhenSystemHasSingleMonomials(inputSystem)) {
    return;
  }
  this->substitutionsProvider.sampleCoefficient = this->sampleCoefficient;
  this->reportRAMUsage();
  this->substitutionsProvider.computeArbitrarySubstitutions(
    this->recursionCounterSerreLikeSystem
  );
  this->reportRAMUsage();
  List<Coefficient>& arbitrarySubstitutions =
  this->substitutionsProvider.arbitrarySubstitutions;
  std::stringstream reportStreamHeuristics;
  if (this->groebner.flagDoProgressReport) {
    reportStreamHeuristics
    << "Attempting the arbitrary substitutions: "
    << arbitrarySubstitutions.toStringCommaDelimited()
    << ".<br>";
  }
  if (this->isSolvedSystem(inputSystem)) {
    this->flagSystemSolvedOverBaseField = true;
    this->flagSystemProvenToHaveSolution = true;
    this->backSubstituteIntoPolynomialSystem(this->impliedSubstitutions);
    return;
  }
  for (int i = 0; i < arbitrarySubstitutions.size; i ++) {
    const Coefficient& arbitrarySubstitution = arbitrarySubstitutions[i];
    int preferredSubstitutionIndex =
    this->getPreferredSerreSystemSubstitutionIndex(inputSystem);
    if (this->groebner.flagDoProgressReport) {
      MonomialPolynomial monomial(preferredSubstitutionIndex);
      reportStreamHeuristics
      << "Attempting arbitrary substitution "
      << monomial.toString(&this->format())
      << " = "
      << arbitrarySubstitution
      << "; ["
      << i + 1
      << " out of "
      << arbitrarySubstitutions.size
      << "]"
      << "<br>";
      report3.report(reportStreamHeuristics.str());
    }
    this->trySettingValueToVariable(inputSystem, arbitrarySubstitution);
    if (this->flagSystemSolvedOverBaseField) {
      return;
    }
    inputSystem = systemBeforeHeuristics;
    if (this->groebner.flagDoProgressReport) {
      MonomialPolynomial monomial(preferredSubstitutionIndex);
      reportStreamHeuristics
      << "<br>The substitution  "
      << monomial.toString(&this->groebner.format)
      << "="
      << arbitrarySubstitution
      << ";"
      << " did not produce a solution over the base field ";
      if (
        this->computationUsedInRecursiveCalls.getElement().
        flagSystemProvenToHaveNoSolution
      ) {
        reportStreamHeuristics
        << " as it resulted in a system which has no solution. ";
      } else {
        reportStreamHeuristics
        << " as it resulted in a system which "
        << "exceeded the computation limits. ";
      }
      report3.report(reportStreamHeuristics.str());
    }
  }
  inputSystem = startingSystemNoModifications;
}

template <class Coefficient>
std::string GroebnerBasisComputation<Coefficient>::toStringDivision(
  Polynomial<Coefficient>& toBeDivided
) {
  std::stringstream out;
  out
  << "Dividing: "
  << toBeDivided.toString()
  << "<br>by:<br>"
  << this->basis.toStringCommaDelimited();
  return out.str();
}

template <class Coefficient>
std::string PolynomialSystem<Coefficient>::toStringPolynomialSystemSummary(
  const List<Polynomial<Coefficient> >& inputSystem
) const {
  std::stringstream out;
  out << "Total equations: " << inputSystem.size;
  int totalMonomials = 0;
  for (const Polynomial<Coefficient>& equation : inputSystem) {
    totalMonomials += equation.size();
  }
  out << " with " << totalMonomials << " monomials total.";
  return out.str();
}

template <class Coefficient>
std::string PolynomialSystem<Coefficient>::toStringCalculatorInputFromSystem(
  const List<Polynomial<Coefficient> >& inputSystem
) const {
  std::stringstream out;
  if (this->flagTryDirectlySolutionOverAlgebraicClosure) {
    out << "FindOneSolutionSerreLikePolynomialSystemAlgebraicUpperLimit";
  } else {
    out << "FindOneSolutionSerreLikePolynomialSystemUpperLimit";
  }
  FormatExpressions format;
  format = this->groebner.format;
  out
  << "{}("
  << "maximumPolynomialOperations="
  << this->groebner.computationLimits.maximumPolynomialDivisions
  << ", maximumMonomialOperations="
  << this->groebner.computationLimits.maximumMonomialOperations
  << ", ";
  for (int j = 0; j < inputSystem.size; j ++) {
    out << inputSystem[j].toString(&format);
    if (j != inputSystem.size - 1) {
      out << ", ";
    }
  }
  out << ")";
  return out.str();
}

template <class Coefficient>
int64_t PolynomialSystem<Coefficient>::ramUseApproximately() {
  if (
    this->recursionSystemRoot == nullptr || this->recursionSystemRoot == this
  ) {
    return RamUsageComputation::byteSize(*this);
  }
  return RamUsageComputation::byteSize(*this->recursionSystemRoot);
}

template <class Coefficient>
void PolynomialSystem<Coefficient>::reportRAMUsage() {
  if (this->recursionSystemRoot == nullptr) {
    return;
  }
  this->recursionSystemRoot->reportRAMUsageRootLevel();
}

template <class Coefficient>
int64_t PolynomialSystem<Coefficient>::RamMemoryComputer::call() {
  if (this->owner == nullptr) {
    return 0;
  }
  this->owner->reportRAMUsageRootLevel();
  return this->owner->ramUseApproximately();
}

template <class Coefficient>
void PolynomialSystem<Coefficient>::reportRAMUsageRootLevel() {
  if (!this->groebner.flagDoProgressReport) {
    return;
  }
  if (this->ramMemoryReport == nullptr) {
    return;
  }
  if (this->ramMemoryReport->tickAndWantReport()) {
    this->ramMemoryReport->reportStream()
    << "Polynomial solver approximate heap RAM allocation: <b>"
    << StringRoutines::toStringWithCommas(this->ramUseApproximately())
    << "</b>.";
    this->ramMemoryReport->report();
  }
}

template <class Coefficient>
void PolynomialSystem<Coefficient>::setSerreLikeSolutions() {
  if (
    this->solutionsFound.cardinalitySelection ==
    this->solutionsFound.numberOfElements
  ) {
    return;
  }
  for (int i = 0; i < this->solutionsFound.numberOfElements; i ++) {
    if (!this->solutionsFound.selected[i]) {
      this->setSerreLikeSolutionIndex(i, this->sampleCoefficient.zero());
    }
  }
}

template <class Coefficient>
void PolynomialSystem<Coefficient>::solveSerreLikeSystem(
  List<Polynomial<Coefficient> >& inputSystem
) {
  STACK_TRACE("PolynomialSystem::solveSerreLikeSystem");
  this->flagSystemProvenToHaveNoSolution = false;
  this->flagSystemSolvedOverBaseField = false;
  this->flagSystemProvenToHaveSolution = false;
  this->recursionCounterSerreLikeSystem = 0;
  this->groebner.computationLimits.numberPolynomialDivisions = 0;
  this->numberOfSerreSystemComputations = 0;
  this->groebner.format.flagSuppressModP = true;
  this->recursionSystemRoot = this;
  int numberOfVariables = 0;
  List<Polynomial<Coefficient> > workingSystem = inputSystem;
  workingSystem.addListOnTop(this->hintEquations);
  for (int i = 0; i < workingSystem.size; i ++) {
    numberOfVariables =
    MathRoutines::maximum(
      numberOfVariables, workingSystem[i].minimalNumberOfVariables()
    );
  }
  this->systemSolution.initializeFillInObject(
    numberOfVariables, this->sampleCoefficient.zero()
  );
  this->solutionsFound.initialize(numberOfVariables);
  ProgressReport report;
  std::stringstream reportStream;
  if (this->groebner.flagDoProgressReport) {
    this->reportRAMUsageRootLevel();
    reportStream
    << "Solving system:<br>"
    << this->toStringCalculatorInputFromSystem(inputSystem);
    reportStream
    << "<br>"
    << this->groebner.toStringLetterOrder(numberOfVariables);
    report.report(reportStream.str());
  }
  if (this->algebraicClosure == nullptr) {
    this->flagTryDirectlySolutionOverAlgebraicClosure = false;
  }
  this->flagNeedAlgebraicClosure =
  this->flagTryDirectlySolutionOverAlgebraicClosure;
  if (!this->flagTryDirectlySolutionOverAlgebraicClosure) {
    this->flagUsingAlgebraicClosure = false;
    this->solveSerreLikeSystemRecursively(workingSystem);
  }
  if (
    this->algebraicClosure != nullptr &&
    !this->flagSystemSolvedOverBaseField &&
    !this->flagSystemProvenToHaveNoSolution &&
    this->flagNeedAlgebraicClosure
  ) {
    if (this->groebner.flagDoProgressReport) {
      if (!this->flagTryDirectlySolutionOverAlgebraicClosure) {
        reportStream
        << "<br><b>Failed to solve system over the rationals... </b>";
      }
      reportStream
      << "<br><b>Attempting to solve allowing algebraic extensions.</b> ";
      report.report(reportStream.str());
    }
    this->reportRAMUsage();
    this->flagUsingAlgebraicClosure = true;
    this->solveSerreLikeSystemRecursively(workingSystem);
  }
  if (!this->flagSystemSolvedOverBaseField) {
    if (this->hintEquations.size > 0) {
      global.fatal
      << "I got a non-empty set of hint equations but "
      << "I couldn't solve the system. "
      << global.fatal;
    }
    return;
  }
  this->setSerreLikeSolutions();
  PolynomialSubstitution<Coefficient> substitution;
  this->getSubstitutionFromPartialSolutionSerreLikeSystem(substitution);
  workingSystem = inputSystem;
  for (int i = 0; i < workingSystem.size; i ++) {
    workingSystem[i].substitute(substitution, this->sampleCoefficient.one());
    if (!workingSystem[i].isEqualToZero()) {
      global.fatal
      << "<br>"
      << "Function solveSerreLikeSystem reports to "
      << "have found a solution over the base field, "
      << "but substituting the solution back to the original "
      << "system does not yield a zero system of equations. "
      << "More precisely, "
      << "the reported solution was "
      << this->toStringSerreLikeSolution()
      << " but substitution in equation "
      << inputSystem[i].toString()
      << " yields "
      << workingSystem[i].toString()
      << ". Calculator input: <br>"
      << this->toStringCalculatorInputFromSystem(inputSystem)
      << " <br>"
      << global.fatal;
    }
  }
}

template <class Coefficient>
std::string PolynomialSystem<Coefficient>::toStringSerreLikeSolution() const {
  STACK_TRACE("PolynomialSystem::toStringSerreLikeSolution");
  std::stringstream out;
  Polynomial<Rational> monomial;
  for (int i = 0; i < this->systemSolution.size; i ++) {
    if (this->solutionsFound.selected[i]) {
      monomial.makeMonomial(i, 1, 1);
      out
      << " "
      << monomial.toString(&this->groebner.format)
      << " = "
      << this->systemSolution[i]
      << ";";
    }
  }
  return out.str();
}

template <class Coefficient>
void PolynomialSystem<Coefficient>::setSerreLikeSolutionIndex(
  int index, const Coefficient& inputConstant
) {
  this->systemSolution[index] = inputConstant;
  if (this->solutionsFound.selected[index]) {
    global.fatal
    << "Attempting to set "
    << "value to a variable whose value has already been computed. "
    << global.fatal;
  }
  this->solutionsFound.addSelectionAppendNewIndex(index);
}

template <class Coefficient>
bool Polynomial<Coefficient>::leastCommonMultipleOneVariable(
  const Polynomial<Coefficient>& left,
  const Polynomial<Coefficient>& right,
  Polynomial<Coefficient>& output,
  std::stringstream* commentsOnFailure
) {
  STACK_TRACE("Polynomial::leastCommonMultipleOneVariable");
  Polynomial<Coefficient> divisor;
  if (
    !Polynomial<Coefficient>::greatestCommonDivisorOneVariable(
      left, right, divisor, commentsOnFailure
    )
  ) {
    return false;
  }
  Polynomial<Coefficient> product = left;
  Polynomial<Coefficient> remainder;
  product *= right;
  product.divideBy(
    divisor,
    output,
    remainder,
    &MonomialPolynomial::orderDegreeThenLeftLargerWins()
  );
  if (!remainder.isEqualToZero()) {
    global.fatal
    << "In least common multiple computation: "
    << "remainder when dividing by greatest common divisor not zero."
    << global.fatal;
  }
  output.scaleNormalizeLeadingMonomial(nullptr);
  return true;
}

template <class Coefficient>
bool Polynomial<Coefficient>::leastCommonMultiple(
  const Polynomial<Coefficient>& left,
  const Polynomial<Coefficient>& right,
  Polynomial<Coefficient>& output,
  const Coefficient& one,
  std::stringstream* commentsOnFailure
) {
  STACK_TRACE("Polynomial::leastCommonMultiple");
  if (left.isEqualToZero() || right.isEqualToZero()) {
    global.fatal
    << "Least common multiple of zero polynomials is not allowed. "
    << global.fatal;
  }
  int numberOfVariables =
  MathRoutines::maximum(
    left.minimalNumberOfVariables(), right.minimalNumberOfVariables()
  );
  if (numberOfVariables <= 1) {
    return
    Polynomial<Coefficient>::leastCommonMultipleOneVariable(
      left, right, output, commentsOnFailure
    );
  }
  Polynomial<Coefficient> leftBuffer;
  Polynomial<Coefficient> rightBuffer;
  leftBuffer = left;
  rightBuffer = right;
  Polynomial<Coefficient> oneMinusT;
  List<Polynomial<Coefficient> > basis;
  leftBuffer.scaleNormalizeLeadingMonomial(
    &MonomialPolynomial::orderDefault()
  );
  rightBuffer.scaleNormalizeLeadingMonomial(
    &MonomialPolynomial::orderDefault()
  );
  oneMinusT.makeMonomial(numberOfVariables, 1, one);
  leftBuffer *= oneMinusT;
  oneMinusT *= - 1;
  oneMinusT += one;
  rightBuffer *= oneMinusT;
  basis.setSize(0);
  basis.addOnTop(leftBuffer);
  basis.addOnTop(rightBuffer);
  GroebnerBasisComputation<Coefficient> computation;
  computation.format.flagSuppressModP = true;
  computation.format.makeAlphabetXYZUW();
  computation.polynomialOrder.monomialOrder =
  MonomialPolynomial::orderForGreatestCommonDivisor();
  computation.computationLimits.maximumMonomialOperations = - 1;
  if (!computation.transformToReducedGroebnerBasis(basis, false)) {
    if (commentsOnFailure != nullptr) {
      *commentsOnFailure
      << "Unexpected: failed to transform to reduced "
      << "Groebner basis. ";
    }
    return false;
  }
  int maximalMonomialNoTIndex = - 1;
  Rational maximaltotalDegree;
  MonomialPolynomial currentLeading;
  for (int i = basis.size - 1; i >= 0; i --) {
    basis[i].getIndexLeadingMonomial(
      &currentLeading, nullptr, &computation.polynomialOrder.monomialOrder
    );
    if (currentLeading(numberOfVariables) == 0) {
      if (maximalMonomialNoTIndex == - 1) {
        maximaltotalDegree = currentLeading.totalDegree();
        maximalMonomialNoTIndex = i;
      }
      if (maximaltotalDegree < currentLeading.totalDegree()) {
        maximaltotalDegree = currentLeading.totalDegree();
        maximalMonomialNoTIndex = i;
      }
    }
  }
  if (maximalMonomialNoTIndex == - 1) {
    global.fatal
    << "Failed to obtain the least common multiple of: "
    << left.toString(&computation.format)
    << " and "
    << right.toString(&computation.format)
    << ". "
    << "The list of polynomials is: ";
    for (int i = 0; i < basis.size; i ++) {
      global.fatal << basis[i].toString(&computation.format) << ", ";
    }
    global.fatal << global.fatal;
  }
  output = basis[maximalMonomialNoTIndex];
  output.setNumberOfVariablesSubstituteDeletedByOne(numberOfVariables);
  output.scaleNormalizeLeadingMonomial(&MonomialPolynomial::orderDefault());
  return true;
}

template <class Coefficient>
bool Polynomial<Coefficient>::greatestCommonDivisorOneVariableDefault(
  const Polynomial<Coefficient>& left,
  const Polynomial<Coefficient>& right,
  Polynomial<Coefficient>& output,
  std::stringstream* commentsOnFailure
) {
  STACK_TRACE("Polynomial::greatestCommonDivisorOneVariableDefault");
  Polynomial<Coefficient> leftCopy = left;
  Polynomial<Coefficient> rightCopy = right;
  Polynomial<Coefficient> quotient;
  Polynomial<Coefficient> remainder;
  if (
    !leftCopy.hasNonNegativeIntegralExponents() ||
    !rightCopy.hasNonNegativeIntegralExponents()
  ) {
    global.fatal
    << "Your inputs are expected to have "
    << "non-negative integral powers. Instead, they are: "
    << leftCopy.toString(FormatExpressions::defaultFormat())
    << " and "
    << rightCopy.toString(FormatExpressions::defaultFormat())
    << global.fatal;
  }
  if (
    left.minimalNumberOfVariables() > 1 || right.minimalNumberOfVariables() > 1
  ) {
    if (commentsOnFailure != nullptr) {
      *commentsOnFailure
      << "This greatest common divisor computation "
      << "method requires one variable.";
    }
    return false;
  }
  leftCopy.scaleNormalizeLeadingMonomial(nullptr);
  rightCopy.scaleNormalizeLeadingMonomial(nullptr);
  // We are re-implementing MathRoutines::greatestCommonDivisor,
  // as this may be a performance-sensitive function.
  while (!rightCopy.isEqualToZero()) {
    leftCopy.divideBy(
      rightCopy,
      quotient,
      remainder,
      &MonomialPolynomial::orderDegreeThenLeftLargerWins()
    );
    if (
      !remainder.isEqualToZero() &&
      remainder.totalDegree() >= rightCopy.totalDegree()
    ) {
      global.fatal
      << "Univariate polynomial division of "
      << leftCopy.toString(FormatExpressions::defaultFormat())
      << " by "
      << rightCopy.toString(FormatExpressions::defaultFormat())
      << " yields remainder "
      << remainder.toString(FormatExpressions::defaultFormat())
      << " which does not reduce the degree. "
      << global.fatal;
    }
    leftCopy = rightCopy;
    rightCopy = remainder;
  }
  output = leftCopy;
  output.scaleNormalizeLeadingMonomial(nullptr);
  return true;
}

template <class Coefficient>
bool Polynomial<Coefficient>::greatestCommonDivisor(
  const Polynomial<Coefficient>& left,
  const Polynomial<Coefficient>& right,
  Polynomial<Coefficient>& output,
  const Coefficient& one,
  std::stringstream* commentsOnFailure
) {
  STACK_TRACE("Polynomial::greatestCommonDivisor");
  if (left.isEqualToZero() || right.isEqualToZero()) {
    global.fatal
    << "Greatest common divisor including zeroes not allowed. "
    << "Your inputs: "
    << left.toStringPretty()
    << ", "
    << right.toStringPretty()
    << global.fatal;
  }
  if (
    left.minimalNumberOfVariables() <= 1 &&
    right.minimalNumberOfVariables() <= 1
  ) {
    return
    Polynomial<Coefficient>::greatestCommonDivisorOneVariable(
      left, right, output, commentsOnFailure
    );
  }
  Polynomial<Coefficient> leastCommonMultipleBuffer;
  Polynomial<Coefficient> productBuffer;
  Polynomial<Coefficient> remainderBuffer;
  if (
    !Polynomial<Coefficient>::leastCommonMultiple(
      left, right, leastCommonMultipleBuffer, one, commentsOnFailure
    )
  ) {
    return false;
  }
  productBuffer = left;
  productBuffer *= right;
  productBuffer.divideBy(
    leastCommonMultipleBuffer,
    output,
    remainderBuffer,
    &MonomialPolynomial::orderForGreatestCommonDivisor()
  );
  if (!remainderBuffer.isEqualToZero() || output.isEqualToZero()) {
    FormatExpressions format;
    format.polynomialAlphabet.addOnTop(MathMLAndLatex("x", "x"));
    format.polynomialAlphabet.addOnTop(MathMLAndLatex("y", "y"));
    global.fatal
    << "<br>While computing the gcd of left = "
    << left.toString(&format)
    << "<br>and right = "
    << right.toString(&format)
    << "<br>I got that left * right = "
    << productBuffer.toString(&format)
    << "<br>, and that lcm(left, right) = "
    << leastCommonMultipleBuffer.toString(&format)
    << "<br>but at the same time "
    << "right * left divided by lcm (left, right) equals<br>"
    << output.toString(&format)
    << "<br>with remainder "
    << remainderBuffer.toString(&format)
    << ", which is imposible."
    << global.fatal;
  }
  output.scaleNormalizeLeadingMonomial(&MonomialPolynomial::orderDefault());
  return true;
}

template <class Coefficient>
PolynomialFactorizationUnivariate<Coefficient>::
PolynomialFactorizationUnivariate() {
  this->computations = 0;
  this->maximumComputations = - 1;
  this->maximumDegree = - 1;
  this->algorithm = "[unknown]";
}

template <class Coefficient>
bool PolynomialFactorizationUnivariate<Coefficient>::basicChecks(
  std::stringstream* commentsOnFailure
) {
  if (this->current.minimalNumberOfVariables() > 1) {
    if (commentsOnFailure != nullptr) {
      *commentsOnFailure
      << "I haven't been taught how to factor polynomials "
      << "with more than 1 variable. ";
    }
    return false;
  }
  if (this->current.minimalNumberOfVariables() == 0) {
    if (commentsOnFailure != nullptr) {
      *commentsOnFailure << "Factoring constant polynomials is not allowed. ";
    }
    return false;
  }
  if (this->current.isEqualToZero()) {
    if (commentsOnFailure != nullptr) {
      *commentsOnFailure << "Factoring zero is not allowed. ";
    }
    return false;
  }
  if (!this->current.hasSmallIntegralPositivePowers(nullptr)) {
    if (commentsOnFailure != nullptr) {
      *commentsOnFailure
      << "Polynomial is expected to have sufficiently "
      << "small non-negative integer powers. ";
    }
    return false;
  }
  if (this->current.totalDegree() > this->maximumDegree) {
    if (commentsOnFailure != nullptr) {
      *commentsOnFailure
      << "The degree of the input is larger than the "
      << "maximum allowed for the "
      << this->algorithm
      << " algorithm: "
      << this->maximumDegree
      << ". ";
    }
    return false;
  }
  return true;
}

template <class Coefficient>
template <class OneFactorFinder>
bool PolynomialFactorizationUnivariate<Coefficient>::factor(
  const Polynomial<Coefficient>& input,
  OneFactorFinder& algorithm,
  std::stringstream* comments,
  std::stringstream* commentsOnFailure
) {
  STACK_TRACE("PolynomialFactorizationUnivariate::factor");
  this->clear();
  this->original = input;
  if (this->original.isConstant(&this->constantFactor)) {
    return true;
  }
  this->current = this->original;
  this->constantFactor =
  this->current.scaleNormalizeLeadingMonomial(
    &MonomialPolynomial::orderDefault()
  );
  this->constantFactor.invert();
  this->nonReduced.addOnTop(this->current);
  this->maximumDegree = algorithm.maximumDegree;
  this->algorithm = algorithm.name();
  if (!this->basicChecks(commentsOnFailure)) {
    return false;
  }
  algorithm.output = this;
  while (this->nonReduced.size > 0) {
    this->current = this->nonReduced.popLastObject();
    // The algorithm is allowed to store state between factorization attempts.
    if (!algorithm.oneFactor(comments, commentsOnFailure)) {
      if (commentsOnFailure != nullptr) {
        *commentsOnFailure << "Failed to factor: " << this->current.toString();
      }
      return false;
    }
  }
  this->nonReduced.quickSortAscending();
  this->reduced.quickSortAscending();
  this->checkFactorization();
  return true;
}

template <class Coefficient>
bool PolynomialFactorizationUnivariate<Coefficient>::accountNonReducedFactor(
  Polynomial<Coefficient>& incoming
) {
  STACK_TRACE("PolynomialFactorizationUnivariate::accountNonReducedFactor");
  incoming.scaleNormalizeLeadingMonomial(&MonomialPolynomial::orderDefault());
  Polynomial<Coefficient> quotient;
  Polynomial<Coefficient> remainder;
  this->current.divideBy(
    incoming, quotient, remainder, &MonomialPolynomial::orderDefault()
  );
  if (!remainder.isEqualToZero()) {
    return false;
  }
  this->nonReduced.addOnTop(incoming);
  if (quotient.isConstant()) {
    FormatExpressions format;
    format.flagSuppressModP = true;
    format.polynomialAlphabet.addOnTop(MathMLAndLatex("x", "x"));
    global.fatal
    << "While factoring: "
    << this->original.toString(&format)
    << "\nSub-factor: "
    << this->current.toString(&format)
    << "\nAccounting non-reduced factor:\n"
    << incoming.toString(&format)
    << "\nof:\n"
    << this->current.toString(&format)
    << "\nmust result in degree drop. "
    << global.fatal;
  }
  this->nonReduced.addOnTop(quotient);
  return true;
}

template <class Coefficient>
void PolynomialFactorizationUnivariate<Coefficient>::clear() {
  this->reduced.clear();
  this->nonReduced.clear();
  this->computations = 0;
}

template <class Coefficient>
bool PolynomialFactorizationUnivariate<Coefficient>::
hasLinearAndQuadraticFactorsOnly() {
  for (const Polynomial<Coefficient>& factor : this->reduced) {
    if (factor.totalDegree() > 2) {
      return false;
    }
  }
  for (const Polynomial<Coefficient>& factor : this->nonReduced) {
    if (factor.totalDegree() > 2) {
      return false;
    }
  }
  return true;
}

template <class Coefficient>
bool PolynomialFactorizationUnivariate<Coefficient>::accountReducedFactor(
  Polynomial<Coefficient>& incoming, bool accountQuotientAsNonReduced
) {
  STACK_TRACE("PolynomialFactorizationUnivariate::accountReducedFactor");
  if (incoming.isConstant()) {
    global.fatal
    << "Constant factors are not to be accounted. "
    << global.fatal;
  }
  incoming.scaleNormalizeLeadingMonomial(&MonomialPolynomial::orderDefault());
  Polynomial<Coefficient> quotient;
  Polynomial<Coefficient> remainder;
  this->current.divideBy(
    incoming, quotient, remainder, &MonomialPolynomial::orderDefault()
  );
  if (!remainder.isEqualToZero()) {
    return false;
  }
  this->reduced.addOnTop(incoming);
  if (accountQuotientAsNonReduced || quotient.isConstant()) {
    Coefficient extraFactor;
    if (quotient.isConstant(&extraFactor)) {
      this->constantFactor *= extraFactor;
    } else {
      this->nonReduced.addOnTop(quotient);
    }
  }
  this->current = quotient;
  return true;
}

template <class Coefficient>
bool PolynomialFactorizationUnivariate<Coefficient>::checkFactorization() const {
  STACK_TRACE("PolynomialFactorizationUnivariate::checkFactorization");
  Polynomial<Coefficient> checkComputations;
  checkComputations.makeConstant(this->constantFactor);
  for (int i = 0; i < this->nonReduced.size; i ++) {
    checkComputations *= this->nonReduced[i];
  }
  for (int i = 0; i < this->reduced.size; i ++) {
    checkComputations *= this->reduced[i];
  }
  if (!checkComputations.isEqualTo(this->original)) {
    FormatExpressions format;
    format.flagSuppressModP = true;
    format.polynomialAlphabet.addOnTop(MathMLAndLatex("x", "x"));
    global.fatal
    << "Error in polynomial factorization function. "
    << "Product of factorization: "
    << this->toStringResult(nullptr)
    << " equals "
    << checkComputations.toString(&format)
    << "; expected: "
    << this->original.toString(&format)
    << global.fatal;
  }
  return true;
}

template <class Coefficient>
std::string PolynomialFactorizationUnivariate<Coefficient>::toStringResult(
  FormatExpressions* format
) const {
  std::stringstream out;
  MemorySaving<FormatExpressions> backup;
  if (format == nullptr) {
    format = &backup.getElement();
    format->flagSuppressModP = true;
    format->polynomialAlphabet.addOnTop(MathMLAndLatex("x", "x"));
  }
  std::string constantFactorString = this->constantFactor.toString(format);
  if (this->nonReduced.size + this->reduced.size == 0) {
    return constantFactorString;
  }
  if (constantFactorString == "1") {
    constantFactorString = "";
  }
  if (constantFactorString == "-1" || constantFactorString == "- 1") {
    constantFactorString = "-";
  }
  out << constantFactorString;
  for (int i = 0; i < this->reduced.size; i ++) {
    out << "(" << this->reduced[i].toString(format) << ")";
  }
  if (this->nonReduced.size > 0) {
    out << "[[";
  }
  for (int i = 0; i < this->nonReduced.size; i ++) {
    out << "(" << this->nonReduced[i].toString(format) << ")";
  }
  if (this->nonReduced.size > 0) {
    out << "]]";
  }
  return out.str();
}

// The Cantor-Zassenhaus algorithm:
// https://en.wikipedia.org/wiki/Cantor%E2%80%93Zassenhaus_algorithm
template <
  class PolynomialModuloPolynomialImplementation,
  class PolynomialImplementation,
  class PolynomialModulusImplementation
>
PolynomialFactorizationCantorZassenhaus<
  PolynomialModuloPolynomialImplementation,
  PolynomialImplementation,
  PolynomialModulusImplementation
>::PolynomialFactorizationCantorZassenhaus() {
  this->output = nullptr;
}

template <
  class PolynomialModuloPolynomialImplementation,
  class PolynomialImplementation,
  class PolynomialModulusImplementation
>
bool PolynomialFactorizationCantorZassenhaus<
  PolynomialModuloPolynomialImplementation,
  PolynomialImplementation,
  PolynomialModulusImplementation
>::checkInitialization() const {
  if (this->output == nullptr) {
    global.fatal << "Null output pointer not allowed. " << global.fatal;
  }
  return true;
}

template <
  class PolynomialModuloPolynomialImplementation,
  class PolynomialImplementation,
  class PolynomialModulusImplementation
>
void PolynomialFactorizationCantorZassenhaus<
  PolynomialModuloPolynomialImplementation,
  PolynomialImplementation,
  PolynomialModulusImplementation
>::initialize(const PolynomialImplementation& modulusInitializer) {
  this->current = modulusInitializer;
}

template <
  class PolynomialModuloPolynomialImplementation,
  class PolynomialImplementation,
  class PolynomialModulusImplementation
>
bool PolynomialFactorizationCantorZassenhaus<
  PolynomialModuloPolynomialImplementation,
  PolynomialImplementation,
  PolynomialModulusImplementation
>::oneFactor(std::stringstream* comments, std::stringstream* commentsOnFailure)
{
  STACK_TRACE("PolynomialFactorizationCantorZassenhaus::oneFactor");
  this->checkInitialization();
  this->output->format.flagSuppressModP = true;
  this->current = this->output->current;
  this->one.makeOne(this->output->current.coefficients[0].modulus);
  if (this->one.modulus == 2) {
    if (commentsOnFailure != nullptr) {
      *commentsOnFailure << "Only odd primes allowed. ";
    }
    return false;
  }
  ProgressReport report;
  std::stringstream out;
  out
  << "Find one factor of "
  << this->current.toString(&this->output->format);
  out
  << "Factorization so far: "
  << this->output->toStringResult(&this->output->format);
  report.report(out.str());
  PolynomialImplementation derivative;
  this->current.derivative(derivative);
  PolynomialImplementation candidate;
  if (
    !derivative.greatestCommonDivisor(
      derivative, this->current, candidate, this->one, commentsOnFailure
    )
  ) {
    return false;
  }
  if (!candidate.isConstant()) {
    this->output->accountNonReducedFactorTemplate(candidate);
    return true;
  }
  return this->oneFactorGo(comments, commentsOnFailure);
}

template <
  class PolynomialModuloPolynomialImplementation,
  class PolynomialImplementation,
  class PolynomialModulusImplementation
>
bool PolynomialFactorizationCantorZassenhaus<
  PolynomialModuloPolynomialImplementation,
  PolynomialImplementation,
  PolynomialModulusImplementation
>::hasFactorsOfDifferentDegree(std::stringstream* comments) {
  STACK_TRACE(
    "PolynomialFactorizationCantorZassenhaus::hasFactorsOfDifferentDegree"
  );
  (void) comments;
  int degree = this->current.totalDegreeInt();
  PolynomialModuloPolynomialImplementation currentPower;
  PolynomialModuloPolynomialImplementation currentPowerMinusBaseLetter;
  currentPower = this->baseLetter;
  PolynomialImplementation candidateDivisor;
  currentPower.checkInitialization();
  for (int i = 0; i < degree; i ++) {
    MathRoutines::raiseToPower(
      currentPower, this->one.modulus, this->oneQuotientRing
    );
    currentPowerMinusBaseLetter = currentPower;
    currentPowerMinusBaseLetter -= this->baseLetter;
    if (currentPowerMinusBaseLetter.isEqualToZero()) {
      continue;
    }
    bool expectedToBeTrue =
    this->current.greatestCommonDivisor(
      this->current,
      currentPowerMinusBaseLetter.value,
      candidateDivisor,
      this->one,
      nullptr
    );
    if (!expectedToBeTrue) {
      global.fatal
      << "Unexpected failure to compute greatest common divisor of "
      << this->current
      << " and "
      << currentPowerMinusBaseLetter.value
      << ". "
      << global.fatal;
    }
    if (comments != nullptr) {
      std::string xLetter = this->output->format.polynomialLatexLetter(0);
      *comments
      << "<br>GCD: "
      << candidateDivisor.toString(&this->output->format)
      << " of: \\("
      << xLetter
      << "^{"
      << this->one.modulus
      << "^{"
      << degree
      << "}} - "
      << xLetter
      << "\\) "
      << "and \\("
      << this->current.toString(&this->output->format)
      << "\\)";
    }
    if (
      candidateDivisor.totalDegreeInt() > 0 &&
      candidateDivisor.totalDegreeInt() < this->current.totalDegreeInt()
    ) {
      if (comments != nullptr) {
        std::string xLetter = this->output->format.polynomialLatexLetter(0);
        *comments
        << "<br>Found factor: "
        << candidateDivisor.toString(&this->output->format)
        << " by gcd between \\("
        << xLetter
        << "^{"
        << this->one.modulus
        << "^{"
        << degree
        << "}} - "
        << xLetter
        << "\\) "
        << "and \\("
        << this->current.toString(&this->output->format)
        << "\\)";
      }
      this->output->accountNonReducedFactorTemplate(candidateDivisor);
      return true;
    }
  }
  return false;
}

template <
  class PolynomialModuloPolynomialImplementation,
  class PolynomialImplementation,
  class PolynomialModulusImplementation
>
bool PolynomialFactorizationCantorZassenhaus<
  PolynomialModuloPolynomialImplementation,
  PolynomialImplementation,
  PolynomialModulusImplementation
>::divisorFromCandidate(
  const PolynomialImplementation& candidate,
  const std::string& candidateDisplayName,
  std::stringstream* comments
) {
  if (candidate.isEqualToZero()) {
    return false;
  }
  PolynomialImplementation divisor;
  bool mustBeTrue =
  candidate.greatestCommonDivisor(
    candidate, this->current, divisor, this->one, comments
  );
  if (!mustBeTrue) {
    global.fatal << "Failure to find gcd not allowed here. " << global.fatal;
  }
  if (
    divisor.totalDegreeInt() <= 0 ||
    divisor.totalDegreeInt() >= this->current.totalDegreeInt()
  ) {
    return false;
  }
  if (comments != nullptr) {
    Polynomial<ElementZmodP> divisorConverted;
    PolynomialConversions::convertToPolynomial(divisor, divisorConverted);
    *comments
    << "Found divisor \\("
    << this->one.toStringPolynomial(divisorConverted, &this->output->format)
    << "\\) by taking gcd with \\("
    << candidateDisplayName
    << "\\). ";
  }
  this->output->accountNonReducedFactorTemplate(divisor);
  return true;
}

template <
  class PolynomialModuloPolynomialImplementation,
  class PolynomialImplementation,
  class PolynomialModulusImplementation
>
bool PolynomialFactorizationCantorZassenhaus<
  PolynomialModuloPolynomialImplementation,
  PolynomialImplementation,
  PolynomialModulusImplementation
>::handlePrimeDegreeSeparatedFactor(PolynomialImplementation& input) {
  STACK_TRACE(
    "PolynomialFactorizationCantorZassenhaus::"
    "handlePrimeDegreeSeparatedFactor"
  );
  this->checkInitialization();
  int linearTermsToTry = 500;
  if (this->one.modulus < linearTermsToTry) {
    this->one.modulus.isIntegerFittingInInt(&linearTermsToTry);
  }
  List<ElementZmodP> foundRoots;
  ElementZmodP rootCandidate;
  rootCandidate = this->one;
  for (int i = 0; i < linearTermsToTry; i ++) {
    rootCandidate.value = static_cast<unsigned>(i);
    ElementZmodP value = input.evaluate(rootCandidate, this->one.zero());
    if (value.isEqualToZero()) {
      foundRoots.addOnTop(rootCandidate);
    }
  }
  if (foundRoots.size == 0) {
    if (this->one.modulus <= linearTermsToTry) {
      // No linear factors; the current factor is irreducible
      // as it is of prime degree and all of its sub-factors
      // are of equal degree.
      return this->output->accountReducedFactorTemplate(input, true);
    }
    // It is possible that the current factor has
    // linear factors we haven't checked for.
    return false;
  }
  for (int i = 0; i < foundRoots.size; i ++) {
    Polynomial<ElementZmodP> linearFactor;
    linearFactor.makeMonomial(0, 1, this->one);
    linearFactor -= foundRoots[i];
    bool shouldAccountQuotientAsNonReduced = false;
    if (i == foundRoots.size - 1) {
      shouldAccountQuotientAsNonReduced = true;
    }
    if (
      !this->output->accountReducedFactor(
        linearFactor, shouldAccountQuotientAsNonReduced
      )
    ) {
      global.fatal
      << "Failed to account for reduced factor: "
      << linearFactor.toString()
      << global.fatal;
    }
  }
  return true;
}

template <
  class PolynomialModuloPolynomialImplementation,
  class PolynomialImplementation,
  class PolynomialModulusImplementation
>
void PolynomialFactorizationCantorZassenhaus<
  PolynomialModuloPolynomialImplementation,
  PolynomialImplementation,
  PolynomialModulusImplementation
>::initializeOneFactorComputation() {
  STACK_TRACE(
    "PolynomialFactorizationCantorZassenhaus::initializeOneFactorComputation"
  );
  Polynomial<ElementZmodP> polynomial;
  polynomial.makeDegreeOne(1, 0, this->one, this->one.zero());
  this->modulus = this->current;
  this->baseLetter.makeFromModulusAndValue(&this->modulus, polynomial);
  polynomial.makeConstant(this->one);
  this->oneQuotientRing.makeFromModulusAndValue(&this->modulus, polynomial);
  this->oneQuotientRing.checkInitialization();
  this->baseLetter.checkInitialization();
}

template <
  class PolynomialModuloPolynomialImplementation,
  class PolynomialImplementation,
  class PolynomialModulusImplementation
>
bool PolynomialFactorizationCantorZassenhaus<
  PolynomialModuloPolynomialImplementation,
  PolynomialImplementation,
  PolynomialModulusImplementation
>::oneFactorGo(
  std::stringstream* comments, std::stringstream* commentsOnFailure
) {
  STACK_TRACE("PolynomialFactorizationCantorZassenhaus::oneFactorGo");
  (void) commentsOnFailure;
  this->initializeOneFactorComputation();
  if (this->hasFactorsOfDifferentDegree(comments)) {
    return true;
  }
  if (comments != nullptr) {
    *comments
    << "<br>All divisors of "
    << this->current.toString(&this->output->format)
    << " are of equal degree. ";
  }
  return this->handleFactorsOfSameDegree(comments, commentsOnFailure);
}

template <
  class PolynomialModuloPolynomialImplementation,
  class PolynomialImplementation,
  class PolynomialModulusImplementation
>
bool PolynomialFactorizationCantorZassenhaus<
  PolynomialModuloPolynomialImplementation,
  PolynomialImplementation,
  PolynomialModulusImplementation
>::handleFactorsOfSameDegree(
  std::stringstream* comments, std::stringstream* commentsOnFailure
) {
  LargeInteger degree = this->current.totalDegreeInt();
  if (degree.value.isPossiblyPrime(0, true, comments)) {
    if (this->handlePrimeDegreeSeparatedFactor(this->current)) {
      return true;
    }
  }
  this->current.checkInitialization();
  if (this->current.totalDegreeInt() == 1) {
    return this->output->accountReducedFactorTemplate(this->current, true);
  }
  int maximumDivisors = 10;
  if (this->one.modulus < maximumDivisors) {
    this->one.modulus.isIntegerFittingInInt(&maximumDivisors);
  }
  ProgressReport report;
  for (unsigned i = 0; i < static_cast<unsigned>(maximumDivisors); i ++) {
    std::stringstream reportStream;
    reportStream
    << "Looking for factors round "
    << i + 1
    << " out of "
    << maximumDivisors;
    report.report(reportStream.str());
    if (this->oneFactorProbabilityHalf(i, comments, commentsOnFailure)) {
      return true;
    }
  }
  return this->output->accountReducedFactorTemplate(this->current, true);
}

template <
  class PolynomialModuloPolynomialImplementation,
  class PolynomialImplementation,
  class PolynomialModulusImplementation
>
void PolynomialFactorizationCantorZassenhaus<
  PolynomialModuloPolynomialImplementation,
  PolynomialImplementation,
  PolynomialModulusImplementation
>::computeStartingPolynomial(
  unsigned int constant, PolynomialModuloPolynomialImplementation& output
) {
  STACK_TRACE(
    "PolynomialFactorizationCantorZassenhaus::computeStartingPolynomial"
  );
  Polynomial<ElementZmodP> constructed;
  int power = 0;
  int constantTerm = 0;
  if (constant < this->one.modulus) {
    constantTerm = constant;
    power = 1;
  } else {
    constantTerm = 1 + (constant - 1) % (
      this->one.modulus.getUnsignedIntValueTruncated() - 1
    );
    power = 1 + (constant - 1) / (
      this->one.modulus.getUnsignedIntValueTruncated() - 1
    );
    if (power >= this->current.totalDegreeInt()) {
      power = 1;
    }
  }
  ElementZmodP constantModular;
  constantModular.makeFrom(this->one.modulus, constantTerm);
  constructed.makeMonomial(0, power, this->one);
  constructed += constantModular;
  output = this->baseLetter;
  output.setValue(constructed);
}

template <
  class PolynomialModuloPolynomialImplementation,
  class PolynomialImplementation,
  class PolynomialModulusImplementation
>
bool PolynomialFactorizationCantorZassenhaus<
  PolynomialModuloPolynomialImplementation,
  PolynomialImplementation,
  PolynomialModulusImplementation
>::oneFactorProbabilityHalf(
  unsigned int constant,
  std::stringstream* comments,
  std::stringstream* commentsOnFailure
) {
  (void) commentsOnFailure;
  LargeIntegerUnsigned modulus = this->one.modulus;
  int degree = this->current.totalDegreeInt();
  PolynomialModuloPolynomialImplementation startingPolynomial;
  this->computeStartingPolynomial(constant, startingPolynomial);
  PolynomialModuloPolynomialImplementation currentPolynomial;
  PolynomialModuloPolynomialImplementation currentPolynomialPlusOne;
  PolynomialModuloPolynomialImplementation currentPolynomialMinusOne;
  for (int i = 0; i < degree; i ++) {
    currentPolynomial = startingPolynomial;
    LargeInteger power = modulus;
    power.raiseToPower(i + 1);
    power -= 1;
    power /= 2;
    MathRoutines::raiseToPower(
      currentPolynomial, power, this->oneQuotientRing
    );
    if (comments != nullptr) {
      Polynomial<ElementZmodP> converted;
      PolynomialConversions::convertToPolynomial(
        currentPolynomial.getValue(), converted
      );
      *comments
      << "<br>\\(A=x^{\\frac{"
      << modulus
      << "^{"
      << i + 1
      << "} - 1}{2}} = "
      << this->one.toStringPolynomial(converted, &this->output->format)
      << "\\mod "
      << currentPolynomial.modulus()->toString(&this->output->format)
      << "\\)";
    }
    if (
      this->divisorFromCandidate(currentPolynomial.getValue(), "A", comments)
    ) {
      return true;
    }
    currentPolynomialPlusOne = currentPolynomial;
    currentPolynomialPlusOne += this->one;
    if (
      this->divisorFromCandidate(
        currentPolynomialPlusOne.getValue(), "A + 1", comments
      )
    ) {
      return true;
    }
    currentPolynomialMinusOne = currentPolynomial;
    currentPolynomialMinusOne -= this->one;
    if (
      this->divisorFromCandidate(
        currentPolynomialMinusOne.getValue(), "A - 1", comments
      )
    ) {
      return true;
    }
  }
  return false;
}

template <class Coefficient>
std::string PolynomialDivisionReport<Coefficient>::getDivisionLaTeXSlide() {
  STACK_TRACE("PolynomialDivisionReport::getDivisionLaTeXSlide");
  this->checkInitialization();
  std::stringstream out;
  List<Polynomial<Coefficient> >& remainders = this->intermediateRemainders;
  List<Polynomial<Coefficient> >& subtrahends = this->intermediateSubtractands;
  this->owner->format.monomialOrder =
  this->owner->polynomialOrder.monomialOrder;
  bool oneDivisor = (this->owner->basis.size == 1);
  this->allMonomials.clear();
  this->allMonomials.addOnTopNoRepetition(this->startingPolynomial.monomials);
  for (int i = 0; i < remainders.size; i ++) {
    this->allMonomials.addOnTopNoRepetition(remainders[i].monomials);
  }
  for (int i = 0; i < subtrahends.size; i ++) {
    this->allMonomials.addOnTopNoRepetition(subtrahends[i].monomials);
  }
  auto& basis = this->owner->basis;
  for (int i = 0; i < basis.size; i ++) {
    Polynomial<Coefficient>& current = basis[i].element;
    this->allMonomials.addOnTopNoRepetition(current.monomials);
  }
  for (int i = 0; i < this->owner->quotients.size; i ++) {
    this->allMonomials.addOnTopNoRepetition(
      this->owner->quotients[i].monomials
    );
  }
  if (this->owner->remainderDivision.isEqualToZero()) {
    MonomialPolynomial constMonomial;
    constMonomial.makeOne();
    this->allMonomials.addOnTopNoRepetition(constMonomial);
  }
  this->allMonomials.quickSortDescending(
    &this->owner->polynomialOrder.monomialOrder
  );
  List<List<int> > dummyListList;
  List<int> dummyList;
  dummyListList.setSize(this->allMonomials.size);
  dummyList.initializeFillInObject(this->allMonomials.size, - 1);
  this->firstNonZeroIndicesPerIntermediateSubtracand.initializeFillInObject(
    subtrahends.size, 0
  );
  this->highlightMonomialsRemainders.initializeFillInObject(
    remainders.size, dummyListList
  );
  this->highlightMonomialsSubtrahends.initializeFillInObject(
    subtrahends.size, dummyListList
  );
  this->highlightMonomialsQuotients.initializeFillInObject(
    basis.size, dummyListList
  );
  this->highlightMonomialsDivisors.initializeFillInObject(
    basis.size, dummyListList
  );
  this->fcAnswerMonomialsRemainders.initializeFillInObject(
    remainders.size, dummyList
  );
  this->fcAnswerMonomialsSubtrahends.initializeFillInObject(
    subtrahends.size, dummyList
  );
  this->fcAnswerMonomialsQuotients.initializeFillInObject(
    basis.size, dummyList
  );
  this->fcAnswerMonomialsDivisors.initializeFillInObject(
    basis.size, dummyList
  );
  this->uncoverAllMonomialsRemainders.initializeFillInObject(
    remainders.size, 1
  );
  this->uncoverAllMonomialsSubtrahends.initializeFillInObject(
    subtrahends.size, 1
  );
  this->uncoverAllMonomialsQuotients.initializeFillInObject(basis.size, 1);
  this->uncoverAllMonomialsDivisors.initializeFillInObject(basis.size, 1);
  this->uncoverMonomialsFinalRemainder.initializeFillInObject(
    this->allMonomials.size, - 1
  );
  this->additionalHighlightFinalRemainder.initializeFillInObject(
    this->allMonomials.size, - 1
  );
  this->additionalHighlightRemainders.initializeFillInObject(
    this->allMonomials.size, dummyList
  );
  this->highlightAllMonomialsFinalRemainder = - 1;
  int currentSlideNumber = this->firstIndexLatexSlide + 1;
  for (int i = 0; i < remainders.size; i ++) {
    this->computeHighLightsFromRemainder(i, currentSlideNumber);
  }
  for (int i = 0; i < subtrahends.size; i ++) {
    this->firstNonZeroIndicesPerIntermediateSubtracand[i] =
    subtrahends[i].getIndexLeadingMonomial(
      nullptr, nullptr, &this->owner->polynomialOrder.monomialOrder
    );
  }
  this->owner->format.flagUseLatex = true;
  out << "\\renewcommand{\\arraystretch}{1.2}";
  out << "\\begin{longtable}{@{}c";
  for (int i = 0; i < this->allMonomials.size * 2; i ++) {
    out << "@{}c";
  }
  out << "}";
  if (!oneDivisor) {
    out
    << "{\\color{orange}\\textbf{Remainder:} }&"
    << this->getSpacedMonomialsWithHighlightLaTeX(
      this->owner->remainderDivision,
      nullptr,
      nullptr,
      &this->uncoverMonomialsFinalRemainder,
      &this->additionalHighlightFinalRemainder,
      - 1,
      true
    )
    << "\\\\\\hline";
  }
  if (!oneDivisor) {
    out
    << "\\textbf{Divisor(s)} &"
    << "\\multicolumn{"
    << this->allMonomials.size * 2
    << "}{c}{"
    << "\\alertNoH{"
    << this->uncoverAllMonomialsQuotients[0]
    << "}{"
    << "\\textbf{Quotient(s)}"
    << "}"
    << "}"
    << "\\\\";
  }
  for (int i = 0; i < this->owner->basis.size; i ++) {
    if (!oneDivisor) {
      out
      << this->getSpacedMonomialsWithHighlightLaTeX(
        this->owner->basis[i].element,
        &this->highlightMonomialsDivisors[i],
        &this->fcAnswerMonomialsDivisors[i],
        nullptr,
        nullptr,
        this->uncoverAllMonomialsDivisors[i],
        false
      );
    } else {
      out
      << "\\uncover<"
      << this->uncoverAllMonomialsQuotients[0]
      << "->{"
      << "\\alertNoH{"
      << this->uncoverAllMonomialsQuotients[0]
      << "}{"
      << "\\textbf{Quotient: }"
      << "}"
      << "}";
    }
    out << "&";
    out << "\\multicolumn{" << this->allMonomials.size * 2 << "}{c}{";
    out
    << this->getSpacedMonomialsWithHighlightLaTeX(
      this->owner->quotients[i],
      &this->highlightMonomialsQuotients[i],
      &this->fcAnswerMonomialsQuotients[i],
      nullptr,
      nullptr,
      this->uncoverAllMonomialsQuotients[i],
      false
    );
    out << "}";
    out << "\\\\";
    if (!oneDivisor) {
      out << "\\hline";
    }
  }
  out
  << " \\cline{2-"
  << this->allMonomials.size * 2 + 1
  << "}"
  << " \\cline{2-"
  << this->allMonomials.size * 2 + 1
  << "}";
  for (int i = 0; i < remainders.size; i ++) {
    if (i == 0) {
      if (oneDivisor) {
        out
        << "\\multicolumn{1}{c|}{"
        << this->getSpacedMonomialsWithHighlightLaTeX(
          this->owner->basis[0].element,
          &this->highlightMonomialsDivisors[0],
          &this->fcAnswerMonomialsDivisors[i],
          nullptr,
          nullptr,
          0,
          false
        )
        << "}";
      }
    } else {
      out << "\\uncover<" << this->uncoverAllMonomialsRemainders[i] << "->{";
    }
    if (i == remainders.size - 1 && i != 0 && oneDivisor) {
      out
      << "\\uncover<"
      << this->highlightAllMonomialsFinalRemainder
      << "->{"
      << "\\textbf{\\color{orange}Remainder: }"
      << "}";
    }
    out << "&";
    out
    << this->getSpacedMonomialsWithHighlightLaTeX(
      remainders[i],
      &this->highlightMonomialsRemainders[i],
      &this->fcAnswerMonomialsRemainders[i],
      nullptr,
      &this->additionalHighlightRemainders[i],
      this->uncoverAllMonomialsRemainders[i],
      true
    )
    << "\\\\";
    if (i < subtrahends.size) {
      out << "\\uncover<" << this->uncoverAllMonomialsSubtrahends[i] << "->{";
      out
      << "\\uncover<"
      << this->uncoverAllMonomialsSubtrahends[i] + 2
      << "->{\\alertNoH{"
      << this->uncoverAllMonomialsSubtrahends[i] + 2
      << ", "
      << this->uncoverAllMonomialsSubtrahends[i] + 3
      << "}{"
      << "$\\overline{\\phantom{A}}$"
      << "}}";
      out << "&";
      out
      << this->getSpacedMonomialsWithHighlightLaTeX(
        subtrahends[i],
        &this->highlightMonomialsSubtrahends[i],
        &this->fcAnswerMonomialsSubtrahends[i],
        nullptr,
        nullptr,
        this->uncoverAllMonomialsSubtrahends[i],
        true
      );
      out
      << "\\\\\\cline{"
      << this->firstNonZeroIndicesPerIntermediateSubtracand[i] * 2 + 2
      << "-"
      << this->allMonomials.size * 2 + 1
      << "}";
      out << "}";
    }
    if (i != 0) {
      out << "}";
    }
  }
  out << "\\end{longtable}";
  out << "\r\n";
  out << this->divisionLog;
  return out.str();
}

template <class Coefficient>
std::string PolynomialDivisionReport<Coefficient>::
getSpacedMonomialsWithHighlightLaTeX(
  const Polynomial<Coefficient>& polynomial,
  List<List<int> >* slidesToHighlightMonomials,
  List<int>* slidesToFcAnswer,
  List<int>* slidesToUncover,
  List<int>* slidesAdditionalHighlight,
  int slidesToUncoverAllMonomials,
  bool useColumnSeparator
) {
  STACK_TRACE(
    "PolynomialDivisionReport::"
    "getSpacedMonomialsWithHighlightLaTeX"
  );
  (void) slidesToUncoverAllMonomials;
  std::stringstream out;
  bool found = false;
  int countMonomials = 0;
  if (polynomial.isEqualToZero()) {
    if (useColumnSeparator) {
      for (int i = 0; i < this->allMonomials.size * 2 - 1; i ++) {
        out << "&";
      }
    }
    std::stringstream highlightHeadStream;
    std::stringstream highlightTailStream;
    MonomialPolynomial monomial;
    monomial.makeOne();
    int monomialIndex = this->allMonomials.getIndex(monomial);
    if (slidesAdditionalHighlight != nullptr && monomialIndex != - 1) {
      if ((*slidesAdditionalHighlight)[monomialIndex] > 0) {
        highlightHeadStream
        << "{ \\only<"
        << (*slidesAdditionalHighlight)[monomialIndex]
        << "->{\\color{orange}}";
        highlightTailStream << "}";
      }
    }
    if (slidesToFcAnswer != nullptr && monomialIndex != - 1) {
      if ((*slidesToFcAnswer)[monomialIndex] > 1) {
        highlightHeadStream
        << "\\fcAnswer{"
        << (*slidesToFcAnswer)[monomialIndex]
        << "}{";
        highlightTailStream << "}";
      }
    }
    out
    << "$ "
    << highlightHeadStream.str()
    << "0"
    << highlightTailStream.str()
    << "$";
    return out.str();
  }
  for (int i = 0; i < this->allMonomials.size; i ++) {
    int index = polynomial.monomials.getIndex(this->allMonomials[i]);
    if (index == - 1) {
      if (useColumnSeparator) {
        if (i != this->allMonomials.size - 1) {
          out << "&&";
        }
      }
      continue;
    }
    std::string highlightHead;
    std::string highlightTail;
    int fcAnswerSlide = - 1;
    if (slidesToFcAnswer != nullptr) {
      if (i < (*slidesToFcAnswer).size) {
        if ((*slidesToFcAnswer)[i] > 1) {
          fcAnswerSlide = (*slidesToFcAnswer)[i];
          if (slidesToHighlightMonomials != nullptr) {
            (*slidesToHighlightMonomials)[i].addOnTop(fcAnswerSlide);
          }
        }
      }
    }
    if (slidesToUncover != nullptr) {
      if ((*slidesToUncover)[i] > 1) {
        std::stringstream highlightStream;
        highlightStream << "\\uncover<" << (*slidesToUncover)[i] << "->{";
        highlightHead += highlightStream.str();
        highlightTail = "}" + highlightTail;
      }
    }
    if (slidesToHighlightMonomials != nullptr) {
      if ((*slidesToHighlightMonomials)[i].size > 0) {
        highlightHead +=
        "\\alertNoH{" + (*slidesToHighlightMonomials)[i].toStringCommaDelimited
        () +
        "}{";
        highlightTail = "}" + highlightTail;
      }
    }
    if (slidesAdditionalHighlight != nullptr) {
      if ((*slidesAdditionalHighlight)[i] > 0) {
        std::stringstream highlightStream;
        highlightStream
        << "{\\only<"
        << (*slidesAdditionalHighlight)[i]
        << "->{\\color{orange}}";
        highlightHead += highlightStream.str();
        highlightTail = "}" + highlightTail;
      }
    }
    countMonomials ++;
    std::string monomialWithSign =
    Polynomial<Coefficient>::getBlendCoefficientAndMonomial(
      polynomial[index],
      polynomial.coefficients[index],
      true,
      &this->owner->format
    );
    std::string sign = monomialWithSign.substr(0, 1);
    std::string monomialNoSign = monomialWithSign.substr(1);
    if (sign == "-" || found) {
      if (fcAnswerSlide != - 1) {
        out << "\\uncover<" << fcAnswerSlide << "->{";
      }
      out << highlightHead;
      out << "$" << sign << "$";
      out << highlightTail;
      if (fcAnswerSlide != - 1) {
        out << "}";
      }
    }
    found = true;
    if (useColumnSeparator) {
      out << "&";
    } else {
      out << " ";
    }
    if (fcAnswerSlide != - 1) {
      out << "\\fcAnswer{" << fcAnswerSlide << "}{";
    }
    out << highlightHead << "$" << monomialNoSign << "$" << highlightTail;
    if (fcAnswerSlide != - 1) {
      out << "}";
    }
    if (!useColumnSeparator) {
      out << " ";
    }
    if (useColumnSeparator) {
      if (i != this->allMonomials.size - 1) {
        out << "&";
      }
    }
  }
  if (countMonomials != polynomial.size()) {
    out << " Programming ERROR!";
  }
  return out.str();
}

template <class Coefficient>
void PolynomialDivisionReport<Coefficient>::computeHighLightsFromRemainder(
  int remainderIndex, int& currentSlideNumber
) {
  STACK_TRACE("PolynomialDivisionReport::computeHighLightsFromRemainder");
  this->checkInitialization();
  auto& basis = this->owner->basis;
  if (remainderIndex == 0) {
    for (int i = 0; i < this->allMonomials.size; i ++) {
      this->highlightMonomialsRemainders[remainderIndex][i].addOnTop(
        currentSlideNumber
      );
    }
    currentSlideNumber ++;
    for (int j = 0; j < basis.size; j ++) {
      for (int i = 0; i < this->allMonomials.size; i ++) {
        this->highlightMonomialsDivisors[j][i].addOnTop(currentSlideNumber);
      }
      currentSlideNumber ++;
    }
  }
  for (
    int i = 0; i < this->intermediateHighlightedMonomials[remainderIndex].
    size; i ++
  ) {
    int monomialIndex =
    this->allMonomials.getIndex(
      this->intermediateHighlightedMonomials[remainderIndex][i]
    );
    this->additionalHighlightRemainders[remainderIndex][monomialIndex] =
    currentSlideNumber;
    this->additionalHighlightFinalRemainder[monomialIndex] =
    currentSlideNumber;
    this->uncoverMonomialsFinalRemainder[monomialIndex] = currentSlideNumber;
    currentSlideNumber ++;
  }
  MonomialPolynomial constMonomial;
  constMonomial.makeOne();
  int zeroMonomialIndex = this->allMonomials.getIndex(constMonomial);
  if (this->intermediateRemainders[remainderIndex].isEqualToZero()) {
    this->additionalHighlightRemainders[remainderIndex][zeroMonomialIndex] =
    currentSlideNumber;
    this->additionalHighlightFinalRemainder[zeroMonomialIndex] =
    currentSlideNumber;
    currentSlideNumber ++;
  }
  if (remainderIndex == this->intermediateRemainders.size - 1) {
    for (int i = 0; i < basis.size; i ++) {
      this->uncoverAllMonomialsQuotients[i] = currentSlideNumber;
      for (int j = 0; j < this->allMonomials.size; j ++) {
        this->highlightMonomialsQuotients[i][j].addOnTop(currentSlideNumber);
      }
    }
    currentSlideNumber ++;
    this->highlightAllMonomialsFinalRemainder = currentSlideNumber;
  }
  if (remainderIndex >= this->intermediateSelectedDivisors.size) {
    return;
  }
  Polynomial<Coefficient>& currentRemainder =
  this->intermediateRemainders[remainderIndex];
  int indexCurrentDivisor =
  this->intermediateSelectedDivisors[remainderIndex];
  Polynomial<Coefficient>& currentDivisor = basis[indexCurrentDivisor].element;
  MonomialPolynomial divisorLeadingMonomial;
  int indexCurrentDivisorLeadingMonomial =
  currentDivisor.getIndexLeadingMonomial(
    &divisorLeadingMonomial,
    nullptr,
    &this->owner->polynomialOrder.monomialOrder
  );
  int indexCurrentDivisorLeadingMonomialInAllMonomials =
  this->allMonomials.getIndex(divisorLeadingMonomial);
  MonomialPolynomial maximalMonomialCurrentRemainder;
  Coefficient leadingCFCurrentRemainder;
  currentRemainder.getIndexLeadingMonomial(
    &maximalMonomialCurrentRemainder,
    &leadingCFCurrentRemainder,
    &this->owner->polynomialOrder.monomialOrder
  );
  int indexCurrentRemainderLeadingMonomialInAllMonomials =
  this->allMonomials.getIndex(maximalMonomialCurrentRemainder);
  this->highlightMonomialsDivisors[indexCurrentDivisor][
    indexCurrentDivisorLeadingMonomialInAllMonomials
  ].addOnTop(currentSlideNumber);
  this->highlightMonomialsRemainders[remainderIndex][
    indexCurrentRemainderLeadingMonomialInAllMonomials
  ].addOnTop(currentSlideNumber);
  if (remainderIndex == 0) {
    this->divisionLog += "$\\vphantom{\\frac{x^1}{x^1}}$";
  }
  FormatExpressions& format = this->owner->format;
  std::stringstream divisionLogBuilder;
  divisionLogBuilder
  << "\\only<"
  << currentSlideNumber
  << ","
  << currentSlideNumber + 1
  << "| handout:0>{Divide "
  << "\\alertNoH{"
  << currentSlideNumber
  << ","
  << currentSlideNumber + 1
  << "}{"
  << "$"
  << currentRemainder.getBlendCoefficientAndMonomial(
    maximalMonomialCurrentRemainder, leadingCFCurrentRemainder, false, &format
  )
  << "$ "
  << "}"
  << " by "
  << "\\alertNoH{"
  << currentSlideNumber
  << ","
  << currentSlideNumber + 1
  << "}{"
  << "$"
  << currentRemainder.getBlendCoefficientAndMonomial(
    currentDivisor.monomials[indexCurrentDivisorLeadingMonomial],
    currentDivisor.coefficients[indexCurrentDivisorLeadingMonomial],
    false,
    &format
  )
  << "$"
  << "}."
  << "}";
  currentSlideNumber ++;
  this->highlightMonomialsDivisors[indexCurrentDivisor][
    indexCurrentDivisorLeadingMonomialInAllMonomials
  ].addOnTop(currentSlideNumber);
  this->highlightMonomialsRemainders[remainderIndex][
    indexCurrentRemainderLeadingMonomialInAllMonomials
  ].addOnTop(currentSlideNumber);
  int indexCurrentQuotientMonomialInAllMonomials =
  this->allMonomials.getIndex(
    this->intermediateHighestMonomialDividedByHighestMonomial[remainderIndex]
  );
  Polynomial<Coefficient>& currentQuotient =
  this->owner->quotients[indexCurrentDivisor];
  int indexCurrentQuotientMonomial =
  currentQuotient.monomials.getIndex(
    this->intermediateHighestMonomialDividedByHighestMonomial[remainderIndex]
  );
  this->fcAnswerMonomialsQuotients[indexCurrentDivisor][
    indexCurrentQuotientMonomialInAllMonomials
  ] =
  currentSlideNumber;
  currentSlideNumber ++;
  this->highlightMonomialsQuotients[indexCurrentDivisor][
    indexCurrentQuotientMonomialInAllMonomials
  ].addOnTop(currentSlideNumber);
  for (int i = 0; i < currentDivisor.size(); i ++) {
    this->highlightMonomialsDivisors[indexCurrentDivisor][
      this->allMonomials.getIndex(currentDivisor[i])
    ].addOnTop(currentSlideNumber);
  }
  this->uncoverAllMonomialsSubtrahends[remainderIndex] = currentSlideNumber;
  divisionLogBuilder
  << "\\only<"
  << currentSlideNumber
  << ", "
  << currentSlideNumber + 1
  << "| handout:0>{Multiply "
  << "\\alertNoH{"
  << currentSlideNumber
  << ", "
  << currentSlideNumber + 1
  << "}{$"
  << currentQuotient.getBlendCoefficientAndMonomial(
    currentQuotient.monomials[indexCurrentQuotientMonomial],
    currentQuotient.coefficients[indexCurrentQuotientMonomial],
    false,
    &format
  )
  << "$}"
  << " by divisor. "
  << "}";
  currentSlideNumber ++;
  this->highlightMonomialsQuotients[indexCurrentDivisor][
    indexCurrentQuotientMonomialInAllMonomials
  ].addOnTop(currentSlideNumber);
  for (int i = 0; i < currentDivisor.size(); i ++) {
    this->highlightMonomialsDivisors[indexCurrentDivisor][
      this->allMonomials.getIndex(currentDivisor[i])
    ].addOnTop(currentSlideNumber);
  }
  if (
    this->fcAnswerMonomialsSubtrahends[remainderIndex].size !=
    this->allMonomials.size
  ) {
    this->fcAnswerMonomialsSubtrahends[remainderIndex].initializeFillInObject(
      this->allMonomials.size, - 1
    );
  }
  for (
    int i = 0; i < this->intermediateSubtractands[remainderIndex].size(); i
    ++
  ) {
    this->fcAnswerMonomialsSubtrahends[remainderIndex][
      this->allMonomials.getIndex(
        this->intermediateSubtractands[remainderIndex][i]
      )
    ] =
    currentSlideNumber;
  }
  currentSlideNumber ++;
  for (
    int i = 0; i < this->intermediateRemainders[remainderIndex].size(); i ++
  ) {
    this->highlightMonomialsRemainders[remainderIndex][
      this->allMonomials.getIndex(
        this->intermediateRemainders[remainderIndex][i]
      )
    ].addOnTop(currentSlideNumber);
  }
  for (
    int i = 0; i < this->intermediateSubtractands[remainderIndex].size(); i
    ++
  ) {
    this->highlightMonomialsSubtrahends[remainderIndex][
      this->allMonomials.getIndex(
        this->intermediateSubtractands[remainderIndex][i]
      )
    ].addOnTop(currentSlideNumber);
  }
  this->uncoverAllMonomialsRemainders[remainderIndex + 1] = currentSlideNumber;
  divisionLogBuilder
  << "\\only<"
  << currentSlideNumber
  << ", "
  << currentSlideNumber + 1
  << "| handout:0>{subtract last two polynomials.}";
  currentSlideNumber ++;
  for (
    int i = 0; i < this->intermediateRemainders[remainderIndex].size(); i ++
  ) {
    this->highlightMonomialsRemainders[remainderIndex][
      this->allMonomials.getIndex(
        this->intermediateRemainders[remainderIndex][i]
      )
    ].addOnTop(currentSlideNumber);
  }
  for (
    int i = 0; i < this->intermediateSubtractands[remainderIndex].size(); i
    ++
  ) {
    this->highlightMonomialsSubtrahends[remainderIndex][
      this->allMonomials.getIndex(
        this->intermediateSubtractands[remainderIndex][i]
      )
    ].addOnTop(currentSlideNumber);
  }
  if (remainderIndex + 1 >= this->intermediateRemainders.size) {
    global.fatal
    << "Something is wrong: not enough intermediate remainders. "
    << global.fatal;
  }
  for (
    int i = 0; i < this->intermediateRemainders[remainderIndex + 1].size(); i
    ++
  ) {
    this->fcAnswerMonomialsRemainders[remainderIndex + 1][
      this->allMonomials.getIndex(
        this->intermediateRemainders[remainderIndex + 1][i]
      )
    ] =
    currentSlideNumber;
  }
  if (this->intermediateRemainders[remainderIndex + 1].isEqualToZero()) {
    this->fcAnswerMonomialsRemainders[remainderIndex + 1][zeroMonomialIndex] =
    currentSlideNumber;
  }
  currentSlideNumber ++;
  this->divisionLog += divisionLogBuilder.str();
}

template <class Coefficient>
int ArbitrarySubstitutionsProvider<Coefficient>::
preferredVariableForArbitrarySubstitutionProvider(
  Selection& variablesToSolveFor, int bestIndexHeuristically
) {
  if (!this->flagChooseSmallestIndexVariableFirst) {
    return bestIndexHeuristically;
  }
  if (variablesToSolveFor.cardinalitySelection == 0) {
    return bestIndexHeuristically;
  }
  variablesToSolveFor.computeIndicesFromSelection();
  return variablesToSolveFor.elements[0];
}

template <class Coefficient>
ArbitrarySubstitutionsProvider<Coefficient>::ArbitrarySubstitutionsProvider() {
  this->flagChooseSmallestIndexVariableFirst = false;
  this->oneIsFirstWhenRecursionDepthIsMultipleOf = - 1;
  this->computeArbitrarySubstitutionsOverride = nullptr;
}

template <class Coefficient>
void ArbitrarySubstitutionsProvider<Coefficient>::computeArbitrarySubstitutions
(int recursionDepth) {
  STACK_TRACE(
    "ArbitrarySubstitutionsProvider::computeArbitrarySubstitutions"
  );
  if (this->computeArbitrarySubstitutionsOverride != nullptr) {
    this->computeArbitrarySubstitutionsOverride(*this, recursionDepth);
    return;
  }
  if (
    this->oneIsFirstWhenRecursionDepthIsMultipleOf > 0 && (recursionDepth - 1)
    %
    this->oneIsFirstWhenRecursionDepthIsMultipleOf ==
    0
  ) {
    // One comes first.
    this->arbitrarySubstitutions = List<Coefficient>(
      {this->sampleCoefficient.one(), this->sampleCoefficient.zero()}
    );
  } else {
    // Zero comes first.
    this->arbitrarySubstitutions = List<Coefficient>(
      {this->sampleCoefficient.zero(), this->sampleCoefficient.one()}
    );
  }
}

#endif // header_math_general_polynomial_computations_advanced_implementation_ALREADY_INCLUDED
