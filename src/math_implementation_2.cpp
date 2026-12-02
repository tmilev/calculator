#include "general_lists.h"
#include "math_extra_algebraic_numbers.h"
#include "math_general.h"
#include "math_general_implementation.h"

// This value was computed as
// the shortest run time of
// LargeIntegerUnsignedTest::
// multiplicationSpeedKaratsubaDigitBound.
// This can be triggered as of writing by
// running ./calculator test performance.
int LargeIntegerUnsigned::karatsubaIntegerBound = 21;
List<unsigned int> LargeIntegerUnsigned::precomputedPrimesSmallerThan15Bits;
const unsigned int HashConstants::primeConstants[HashConstants::size] =
{
  607,
  1013,
  2207,
  3001,
  4057,
  5419,
  5849,
  6221,
  7057,
  7411,
  7417,
  7681,
  7883,
  8011,
  8209,
  8369,
  8447,
  9539,
  10267,
  10657,
  11489,
  12071,
  12613,
  13933,
  14759
};

void LargeIntegerUnsigned::assignString(const std::string& input) {
  STACK_TRACE("LargeIntegerUnsigned::assignString");
  List<char> digits;
  this->makeZero();
  for (unsigned int i = 0; i < input.size(); i ++) {
    int whichDigit = input[i] - '0';
    if (whichDigit > 9 || whichDigit < 0) {
      global.fatal
      << "LargeIntUnsigned::assignString "
      << "called on the string "
      << input
      << " which does not consist entirely of digits. "
      << "Please note that LargeIntUnsigned::assignString "
      << "is a no-fail function, intended for "
      << "internal use only. If you want to parse arbitrary unsafe "
      << "expressions coming from the user, "
      << "please use the big gun (a.k.a. Calculator). "
      << global.fatal;
    }
    digits.addOnTop(whichDigit);
  }
  this->assignDigits(digits);
}

bool LargeIntegerUnsigned::assignStringFailureAllowed(
  const std::string& input, bool ignoreNonDigits
) {
  STACK_TRACE("LargeIntUnsigned::assignStringFailureAllowed");
  if (input.size() > 10000000) {
    // <- sorry folks, no more than 10 million digits.
    return false;
  }
  this->makeZero();
  List<char> digits;
  for (unsigned int i = 0; i < input.size(); i ++) {
    int whichDigit = input[i] - '0';
    if (whichDigit > 9 || whichDigit < 0) {
      if (!ignoreNonDigits) {
        return false;
      }
    } else {
      digits.addOnTop(whichDigit);
    }
  }
  this->assignDigits(digits);
  return true;
}

void LargeIntegerUnsigned::assignDigits(const List<char>& inputDigits) {
  if (this->carryOverBound == 1000000000) {
    // Fast path.
    return this->assignDigitsWhenCarryOverBoundIsPowerOfTen(inputDigits, 9);
  }
  if (this->carryOverBound == 10) {
    // Fast path.
    this->assignDigitsWhenCarryOverBoundIsPowerOfTen(inputDigits, 1);
  }
  // This is slow!
  this->digits.clear();
  for (char digit : inputDigits) {
    *this *= 10;
    *this += static_cast<unsigned int>(digit);
  }
  this->fitSize();
}

void LargeIntegerUnsigned::assignDigitsWhenCarryOverBoundIsPowerOfTen(
  const List<char>& inputDigits, int powerOfTen
) {
  this->digits.clear();
  for (int i = inputDigits.size - 1; i >= 0; i -= powerOfTen) {
    int start = i - powerOfTen + 1;
    if (start < 0) {
      start = 0;
    }
    int32_t currentReader = 0;
    for (int j = start; j <= i; j ++) {
      int currentDigit = static_cast<int32_t>(inputDigits[j]);
      currentReader = currentReader * 10 + currentDigit;
    }
    this->digits.addOnTop(currentReader);
  }
  this->fitSize();
}

LargeIntegerUnsigned LargeIntegerUnsigned::operator*(
  const LargeIntegerUnsigned& x
) const {
  LargeIntegerUnsigned result;
  LargeIntegerUnsigned::multiply(*this, x, result);
  return result;
}

LargeIntegerUnsigned LargeIntegerUnsigned::operator/(unsigned int divisor)
const {
  LargeIntegerUnsigned result;
  LargeIntegerUnsigned remainder;
  LargeIntegerUnsigned divisorLarge;
  divisorLarge.assignShiftedUInt(divisor, 0);
  this->divideWithRemainder(divisorLarge, result, remainder);
  return result;
}

LargeIntegerUnsigned LargeIntegerUnsigned::operator/(
  const LargeIntegerUnsigned& x
) const {
  LargeIntegerUnsigned result;
  LargeIntegerUnsigned remainder;
  this->divideWithRemainder(x, result, remainder);
  return result;
}

int LargeIntegerUnsigned::operator%(unsigned int x) {
  LargeIntegerUnsigned quotient;
  LargeIntegerUnsigned remainder;
  LargeIntegerUnsigned divisor;
  divisor.assignShiftedUInt(x, 0);
  this->divideWithRemainder(divisor, quotient, remainder);
  int result = 0;
  remainder.isIntegerFittingInInt(&result);
  return result;
}

std::string LargeIntegerUnsigned::multiplicationAlgorithmName(
  LargeIntegerUnsigned::MultiplicationAlgorithm algorithm
) {
  switch (algorithm) {
  case LargeIntegerUnsigned::MultiplicationAlgorithm::DIGIT_BY_DIGIT:
    return "digitByDigit";
  case LargeIntegerUnsigned::MultiplicationAlgorithm::KARATSUBA:
    return "karatsuba";
  }
  return "[unknown]";
}

void LargeIntegerUnsigned::getHexBigEndian(
  int numberOfLeadingZeroesToPadWith, std::string& output
) const {
  List<char> result;
  LargeIntegerUnsigned digit;
  LargeIntegerUnsigned inputCopy = *this;
  while (inputCopy > 0) {
    digit = static_cast<unsigned char>(inputCopy % 256);
    inputCopy /= 256;
    int digitInt = 0;
    digit.isIntegerFittingInInt(&digitInt);
    char digitChar = static_cast<char>(digitInt);
    result.addOnTop(digitChar);
  }
  for (int i = 0; i < numberOfLeadingZeroesToPadWith; i ++) {
    result.addOnTop(0);
  }
  result.reverseElements();
  output.assign(result.objects, static_cast<unsigned>(result.size));
}

bool LargeIntegerUnsigned::writeBigEndianFixedNumberOfBytes(
  List<unsigned char>& outputAppend,
  int desiredNumberOfBytes,
  std::stringstream* commentsOnFailure
) const {
  int startOffset = outputAppend.size;
  this->writeBigEndianBytes(outputAppend, 0);
  int zeroesToPad = desiredNumberOfBytes - outputAppend.size - startOffset;
  if (zeroesToPad > 0) {
    outputAppend.shiftUpExpandOnTopRepeated(startOffset, zeroesToPad);
    for (int i = 0; i < zeroesToPad; i ++) {
      outputAppend[startOffset + i] = 0;
    }
  }
  int bytesTotal = outputAppend.size - startOffset;
  if (bytesTotal != desiredNumberOfBytes) {
    if (commentsOnFailure != nullptr) {
      *commentsOnFailure << "Large integer ";
      *commentsOnFailure
      << "generated "
      << bytesTotal
      << " bytes instead of "
      << "the desired "
      << desiredNumberOfBytes
      << " bytes. ";
    }
    return false;
  }
  return true;
}

void LargeIntegerUnsigned::writeBigEndianBytes(
  List<unsigned char>& outputAppend, bool leadingZeroPad
) const {
  LargeIntegerUnsigned remainder = *this;
  List<unsigned char> digitsReveredOrder;
  while (remainder > 0) {
    int nextDigit = remainder % 256;
    digitsReveredOrder.addOnTop(static_cast<unsigned char>(nextDigit));
    remainder /= 256;
  }
  int padWithZero = 0;
  if (leadingZeroPad) {
    if (digitsReveredOrder.size > 0) {
      if (digitsReveredOrder[digitsReveredOrder.size - 1] >= 128) {
        padWithZero = 1;
      }
    }
  }
  outputAppend.reserve(
    outputAppend.size + digitsReveredOrder.size + padWithZero
  );
  if (padWithZero == 1) {
    outputAppend.addOnTop(0);
  }
  for (int i = digitsReveredOrder.size - 1; i >= 0; i --) {
    outputAppend.addOnTop(digitsReveredOrder[i]);
  }
}

void LargeIntegerUnsigned::makeOne() {
  this->digits.setSize(1);
  this->digits[0] = 1;
}

void LargeIntegerUnsigned::makeZero() {
  this->digits.setSize(1);
  this->digits[0] = 0;
}

void LargeIntegerUnsigned::multiplyByUInt(unsigned int x) {
  LargeIntegerUnsigned otherCopy;
  otherCopy.assignShiftedUInt(x, 0);
  this->multiplyBy(otherCopy);
}

void LargeIntegerUnsigned::multiply(
  const LargeIntegerUnsigned& left,
  const LargeIntegerUnsigned& right,
  LargeIntegerUnsigned& output
) {
  LargeIntegerUnsigned::karatsubaProduct(left, right, output);
}

void LargeIntegerUnsigned::multiplyBy(const LargeIntegerUnsigned& x) {
  LargeIntegerUnsigned::karatsubaProduct(*this, x, *this);
}

void LargeIntegerUnsigned::addUInt(unsigned int x) {
  LargeIntegerUnsigned converter;
  converter.assignShiftedUInt(x, 0);
  (*this) += converter;
}

void LargeIntegerUnsigned::operator*=(const LargeIntegerUnsigned& right) {
  this->multiplyBy(right);
}

void LargeIntegerUnsigned::operator*=(unsigned int x) {
  this->multiplyByUInt(x);
}

void LargeIntegerUnsigned::operator+=(unsigned int x) {
  this->addUInt(x);
}

LargeIntegerUnsigned LargeIntegerUnsigned::operator+(
  const LargeIntegerUnsigned& other
) {
  LargeIntegerUnsigned result = *this;
  result += other;
  return result;
}

void LargeIntegerUnsigned::operator++(int) {
  this->addUInt(1);
}

bool LargeIntegerUnsigned::isIntegerFittingInInt(int* whichInt) const {
  LargeIntegerUnsigned twoToThe31 = 2;
  MathRoutines::raiseToPower(twoToThe31, 31, LargeIntegerUnsigned(1));
  if (*this >= twoToThe31) {
    return false;
  }
  if (whichInt == nullptr) {
    return true;
  }
  *whichInt = 0;
  for (int i = this->digits.size - 1; i >= 0; i --) {
    *whichInt *= LargeIntegerUnsigned::carryOverBound;
    *whichInt += this->digits[i];
  }
  return true;
}

bool LargeIntegerUnsigned::isGreaterThanOrEqualTo(
  const LargeIntegerUnsigned& x
) const {
  if (this->digits.size > x.digits.size) {
    return true;
  }
  if (this->digits.size < x.digits.size) {
    return false;
  }
  for (int i = this->digits.size - 1; i >= 0; i --) {
    if (x.digits[i] > this->digits[i]) {
      return false;
    }
    if (x.digits[i] < this->digits[i]) {
      return true;
    }
  }
  return true;
}

bool LargeIntegerUnsigned::isPossiblyPrimeMillerRabinOnce(
  unsigned int base,
  int exponentOfThePowerTwoFactorOfNminusOne,
  const LargeIntegerUnsigned& oddFactorOfNminusOne,
  std::stringstream* comments
) {
  STACK_TRACE("LargeIntUnsigned::isPossiblyPrimeMillerRabinOnce");
  if (*this == base) {
    return true;
  }
  if (this->isEqualToOne()) {
    return false;
  }
  ElementZmodP power;
  ElementZmodP one;
  power.modulus = *this;
  power = LargeIntegerUnsigned(base);
  one.makeOne(*this);
  MathRoutines::raiseToPower(power, oddFactorOfNminusOne, one);
  if (power == 1) {
    return true;
  }
  for (int i = 0; i < exponentOfThePowerTwoFactorOfNminusOne; i ++) {
    if (power == - 1) {
      return true;
    }
    if (i == exponentOfThePowerTwoFactorOfNminusOne - 1) {
      if (comments != nullptr) {
        std::stringstream twoPowerContradictionStream;
        std::stringstream twoPowerStream;
        if (i > 0) {
          twoPowerContradictionStream << "2";
          if (i > 1) {
            twoPowerContradictionStream << "^{ " << i << "} \\cdot ";
          }
        }
        twoPowerStream << "2";
        if (exponentOfThePowerTwoFactorOfNminusOne > 1) {
          twoPowerStream
          << "^{"
          << exponentOfThePowerTwoFactorOfNminusOne
          << "}";
        }
        *comments
        << this->toString()
        << " is not prime because \\("
        << base
        << "^{"
        << twoPowerContradictionStream.str()
        << oddFactorOfNminusOne.toString()
        << "} = "
        << power.value.toString()
        << " ~ mod ~"
        << this->toString()
        << " \\)"
        << "<br>If "
        << this->toString()
        << " were prime, we'd have to have that \\("
        << base
        << "^{"
        << twoPowerStream.str()
        << "\\cdot"
        << oddFactorOfNminusOne
        << "} = "
        << base
        << "^{"
        << this->toString()
        << " - 1} = 1 ~mod ~"
        << this->toString()
        << "\\)"
        << "<br> which can be reasoned to contradict the first equality.";
      }
      return false;
    }
    power *= power;
  }
  if (comments != nullptr) {
    *comments << "It appears your number is even. ";
  }
  return false;
}

bool LargeIntegerUnsigned::tryIsPower(
  bool& outputIsPower, LargeInteger& outputBase, int& outputPower
) const {
  STACK_TRACE("LargeIntUnsigned::tryIsPower");
  List<LargeInteger> factors;
  List<int> multiplicities;
  if (!this->factor(factors, multiplicities, 0, 4, nullptr)) {
    return false;
  }
  if (multiplicities.size == 0) {
    outputIsPower = true;
    outputBase = 1;
    outputPower = 0;
    return true;
  }
  if (multiplicities[0] <= 1) {
    outputIsPower = false;
    return true;
  }
  for (int i = 1; i < factors.size; i ++) {
    if (multiplicities[i] != multiplicities[0]) {
      outputIsPower = false;
      return true;
    }
  }
  outputIsPower = true;
  outputBase = 1;
  for (int i = 0; i < factors.size; i ++) {
    outputBase *= factors[i];
  }
  outputPower = multiplicities[0];
  return true;
}

bool LargeIntegerUnsigned::isPossiblyPrimeMillerRabin(
  int numberOfTimesToRun, std::stringstream* comments
) {
  return this->isPossiblyPrime(numberOfTimesToRun, false, comments);
}

bool LargeIntegerUnsigned::isCompositeUsingPrimeDivision(
  List<unsigned int>& primesGenerated,
  bool& outputGuaranteedPrime,
  std::stringstream* comments
) {
  STACK_TRACE("LargeIntUnsigned::isCompositeUsingPrimeDivision");
  outputGuaranteedPrime = false;
  if (this->isEqualToOne() || this->isEqualToZero()) {
    return false;
  }
  if (this->isEven()) {
    if (*this == 2) {
      outputGuaranteedPrime = true;
      return false;
    }
    return true;
  }
  int maximumDivisor = this->maximumDivisorToTryWhenFactoring(- 1);
  LargeIntegerUnsigned::getPrimesEratosthenesSieve(
    static_cast<unsigned>(maximumDivisor), primesGenerated
  );
  for (int i = 0; i < primesGenerated.size; i ++) {
    LargeIntegerUnsigned current = primesGenerated[i];
    if (current >= *this) {
      outputGuaranteedPrime = true;
      return false;
    }
    if (!this->isDivisibleBy(current)) {
      continue;
    }
    if (comments != nullptr) {
      *comments
      << "Number not prime as it is divisible by "
      << primesGenerated[i]
      << ". ";
    }
    return true;
  }
  LargeIntegerUnsigned lastPrime = *primesGenerated.lastObject();
  if (lastPrime * lastPrime >= *this) {
    outputGuaranteedPrime = true;
  }
  return false;
}

bool LargeIntegerUnsigned::isPossiblyPrime(
  int millerRabinTries,
  bool tryDivisionSetTrueFaster,
  std::stringstream* comments
) {
  STACK_TRACE("LargeIntUnsigned::isPossiblyPrime");
  if (this->isEqualToOne()) {
    if (comments != nullptr) {
      *comments << "1 is not prime by definition. ";
    }
    return false;
  }
  if (this->isEven()) {
    if (*this != 2 && comments != nullptr) {
      *comments << "Number " << *this << " is even but not two. ";
    }
    return *this == 2;
  }
  List<unsigned int> aFewPrimes;
  if (tryDivisionSetTrueFaster) {
    bool guaranteedPrime = false;
    if (
      this->isCompositeUsingPrimeDivision(
        aFewPrimes, guaranteedPrime, comments
      )
    ) {
      return false;
    }
    if (guaranteedPrime) {
      return true;
    }
  } else {
    LargeIntegerUnsigned::getPrimesEratosthenesSieve(1000, aFewPrimes);
  }
  if (millerRabinTries > aFewPrimes.size) {
    millerRabinTries = aFewPrimes.size;
  }
  LargeIntegerUnsigned oddFactorOfNminusOne = *this;
  int exponentOfThePowerTwoFactorOfNminusOne = 0;
  oddFactorOfNminusOne --;
  while (oddFactorOfNminusOne.isEven()) {
    oddFactorOfNminusOne /= 2;
    exponentOfThePowerTwoFactorOfNminusOne ++;
  }
  ProgressReport report;
  for (int i = 0; i < millerRabinTries; i ++) {
    if (report.tickAndWantReport()) {
      std::stringstream reportStream;
      reportStream
      << "Testing whether "
      << this->toStringAbbreviate()
      << " is prime using Miller-Rabin test "
      << i + 1
      << " out of "
      << millerRabinTries
      << ". ";
      report.report(reportStream.str());
    }
    if (
      !this->isPossiblyPrimeMillerRabinOnce(
        aFewPrimes[i],
        exponentOfThePowerTwoFactorOfNminusOne,
        oddFactorOfNminusOne,
        comments
      )
    ) {
      return false;
    }
  }
  return true;
}

void LargeIntegerUnsigned::getPrimesEratosthenesSieve(
  unsigned int primesUpToInclusive, List<unsigned int>& output
) {
  List<int> sieve;
  sieve.initializeFillInObject(
    static_cast<signed>(primesUpToInclusive) + 1, 1
  );
  output.reserve(primesUpToInclusive / 2);
  output.size = 0;
  for (unsigned int i = 2; i <= primesUpToInclusive; i ++) {
    if (sieve[static_cast<signed>(i)] == 0) {
      continue;
    }
    output.addOnTop(i);
    for (unsigned int j = i; j <= primesUpToInclusive; j += i) {
      sieve[static_cast<signed>(j)] = 0;
    }
  }
}

LargeIntegerUnsigned LargeIntegerUnsigned::getOne() {
  LargeIntegerUnsigned result;
  result.makeOne();
  return result;
}

bool LargeIntegerUnsigned::operator<(int other) const {
  if (other < 0) {
    return false;
  }
  LargeIntegerUnsigned copyOther;
  copyOther = static_cast<unsigned>(other);
  return *this < copyOther;
}

bool LargeIntegerUnsigned::operator<=(int other) const {
  return !(*this > other);
}

bool LargeIntegerUnsigned::operator>(int other) const {
  if (other < 0) {
    return true;
  }
  LargeIntegerUnsigned copyOther;
  copyOther = static_cast<unsigned>(other);
  return *this > copyOther;
}

bool LargeIntegerUnsigned::operator<(const LargeIntegerUnsigned& other) const {
  return !this->isGreaterThanOrEqualTo(other);
}

bool LargeIntegerUnsigned::operator<(const LargeInteger& other) const {
  if (other.isNegative()) {
    return false;
  }
  return (*this) < other.value;
}

bool LargeIntegerUnsigned::operator>=(const LargeIntegerUnsigned& other) const {
  return this->isGreaterThanOrEqualTo(other);
}

bool LargeIntegerUnsigned::operator>(const LargeIntegerUnsigned& other) const {
  return other < *this;
}

bool LargeIntegerUnsigned::isEven() const {
  if (LargeIntegerUnsigned::carryOverBound % 2 == 0) {
    bool result = (this->digits[0] % 2) == 0;
    return result;
  }
  return ((*this) % 2) == 0;
}

bool LargeIntegerUnsigned::operator==(const LargeIntegerUnsigned& other) const {
  return this->digits == other.digits;
}

bool LargeIntegerUnsigned::operator!=(const LargeIntegerUnsigned& other) const {
  return !((*this) == other);
}

void LargeIntegerUnsigned::operator--(int) {
  if (this->isEqualToZero()) {
    global.fatal
    << "Attemptto subtract "
    << "1 from a large unsigned integer with value 0. "
    << global.fatal;
  }
  this->subtractSmallerPositive(1);
}

void LargeIntegerUnsigned::operator%=(const LargeIntegerUnsigned& other) {
  if (&other == this) {
    this->makeZero();
    return;
  }
  LargeIntegerUnsigned copyMe = *this;
  LargeIntegerUnsigned temp1;
  copyMe.divideWithRemainder(other, temp1, *this);
}

void LargeIntegerUnsigned::operator/=(const LargeIntegerUnsigned& other) {
  if (&other == this) {
    this->makeOne();
    return;
  }
  LargeIntegerUnsigned copyMe = *this;
  LargeIntegerUnsigned temp1;
  copyMe.divideWithRemainder(other, *this, temp1);
}

void LargeIntegerUnsigned::toString(std::string& output) const {
  if (this->isEqualToZero()) {
    output = "0";
    return;
  }
  if (this->digits.size > 1) {
    this->toStringLargeElementDecimal(output);
    return;
  }
  std::stringstream out;
  out << this->digits[0];
  output = out.str();
}

bool LargeIntegerUnsigned::isDivisibleBy(const LargeIntegerUnsigned& divisor) {
  if (divisor > *this || this->isEqualToZero()) {
    return false;
  }
  LargeIntegerUnsigned quotient;
  LargeIntegerUnsigned remainder;
  this->divideWithRemainder(divisor, quotient, remainder);
  return remainder.isEqualToZero();
}

bool LargeIntegerUnsigned::remainderStartIsLargerThanOrEqualToDivisorStart(
  const LargeIntegerUnsigned& remainder, const LargeIntegerUnsigned& divisor
) {
  int remainderIndex = remainder.digits.size - 1;
  for (int i = divisor.digits.size - 1; i >= 0; i --) {
    uint32_t divisorDigit = divisor.digits[i];
    uint32_t remainderDigit = remainder.digits[remainderIndex];
    if (divisorDigit > remainderDigit) {
      return false;
    }
    if (remainderDigit > divisorDigit) {
      return true;
    }
    remainderIndex --;
  }
  return true;
}

void LargeIntegerUnsigned::divideWithRemainder(
  const LargeIntegerUnsigned& divisor,
  LargeIntegerUnsigned& quotientOutput,
  LargeIntegerUnsigned& remainderOutput
) const {
  if (divisor.isEqualToZero()) {
    global.fatal << "Division by zero. " << global.fatal;
  }
  if (divisor.digits.size == 1 && this->digits.size == 1) {
    unsigned quotientDigit = static_cast<unsigned>(
      this->digits[0] / divisor.digits[0]
    );
    unsigned remainderDigit = static_cast<unsigned>(
      this->digits[0] % divisor.digits[0]
    );
    quotientOutput.assignShiftedUInt(quotientDigit, 0);
    remainderOutput.assignShiftedUInt(remainderDigit, 0);
    return;
  }
  if (
    &quotientOutput == &divisor ||
    &quotientOutput == this ||
    &remainderOutput == &divisor ||
    &remainderOutput == this
  ) {
    LargeIntegerUnsigned divisorCopy = divisor;
    LargeIntegerUnsigned thisCopy = *this;
    thisCopy.divideWithRemainder(divisorCopy, quotientOutput, remainderOutput);
    return;
  }
  LargeIntegerUnsigned::divideWithRemainderInternal(
    divisor, quotientOutput, remainderOutput
  );
}

void LargeIntegerUnsigned::divideWithRemainderInternal(
  const LargeIntegerUnsigned& divisor,
  LargeIntegerUnsigned& quotientOutput,
  LargeIntegerUnsigned& remainderOutput
) const {
  if (divisor.isEqualToOne()) {
    quotientOutput = *this;
    remainderOutput.makeZero();
    return;
  }
  remainderOutput = *this;
  quotientOutput.makeZero();
  int32_t currentQuotientDigit = 0;
  uint32_t divisorLeadingDigit = *divisor.digits.lastObject();
  uint32_t divisorLeadRoundedUp = divisor.digits.size >
  1 ? divisorLeadingDigit + 1 : divisorLeadingDigit;
  uint64_t remainderLeadingTwoDigitNumber = 0;
  uint64_t remainderLeadingDigit = 0;
  int remainderBasePower = 0;
  int divisorDigits = divisor.digits.size;
  int iterations = 0;
  int maximumIterations = this->digits.size * 64;
  while (remainderOutput.isGreaterThanOrEqualTo(divisor)) {
    remainderLeadingDigit = *remainderOutput.digits.lastObject();
    remainderBasePower = remainderOutput.digits.size - divisorDigits;
    if (remainderLeadingDigit > divisorLeadingDigit) {
      currentQuotientDigit = static_cast<int>(
        remainderLeadingDigit / divisorLeadRoundedUp
      );
    } else if (
      remainderStartIsLargerThanOrEqualToDivisorStart(
        remainderOutput, divisor
      )
    ) {
      currentQuotientDigit = 1;
    } else {
      remainderLeadingTwoDigitNumber =
      remainderLeadingDigit * LargeIntegerUnsigned::carryOverBound +
      remainderOutput.digits[remainderOutput.digits.size - 2];
      currentQuotientDigit = static_cast<int>(
        remainderLeadingTwoDigitNumber / divisorLeadRoundedUp
      );
      remainderBasePower --;
    }
    remainderOutput.addLargeIntegerUnsignedShiftedTimesDigit(
      divisor, remainderBasePower, - currentQuotientDigit
    );
    quotientOutput.addShiftedUIntSmallerThanCarryOverBound(
      static_cast<unsigned>(currentQuotientDigit), remainderBasePower
    );
    iterations ++;
    if (iterations > maximumIterations) {
      global.fatal
      << "Too many iterations: division of "
      << this->toString()
      << " by "
      << divisor.toString()
      << global.fatal;
    }
  }
}

std::string LargeIntegerUnsigned::toMathML(const FormatExpressions* format)
const {
  (void) format;
  return "<mn>" + this->toString() + "</mn>";
}

std::string LargeIntegerUnsigned::toString(const FormatExpressions* format)
const {
  (void) format;
  // to avoid unused paramater warning
  std::string currentString;
  this->toString(currentString);
  return currentString;
}

void LargeIntegerUnsigned::toStringLargeElementDecimal(std::string& output)
const {
  std::stringstream out;
  if (this->carryOverBound == 1000000000 || this->carryOverBound == 10) {
    std::string currentString;
    int numberOfZeroesInCarryOver = 9;
    if (this->carryOverBound == 10) {
      numberOfZeroesInCarryOver = 1;
    }
    out << (*this->digits.lastObject());
    for (int i = this->digits.size - 2; i >= 0; i --) {
      std::stringstream currentStream;
      currentStream << this->digits[i];
      currentString = currentStream.str();
      if (currentString[0] == '-') {
        out << "[";
      }
      int numberOfZeroesToPad =
      numberOfZeroesInCarryOver - static_cast<signed>(currentString.length());
      for (int j = 0; j < numberOfZeroesToPad; j ++) {
        out << "0";
      }
      out << currentString;
      if (currentString[0] == '-') {
        out << "]";
      }
    }
    output = out.str();
    return;
  }
  unsigned int base = 10;
  int maximumIntegersPerCarryOverBound = 11;
  List<LargeIntegerUnsigned> bufferPowersOfBase;
  int initialNumberOfDigitsEstimate =
  maximumIntegersPerCarryOverBound * this->digits.size;
  int sizeBufferPowersOfBase =
  MathRoutines::minimum(initialNumberOfDigitsEstimate, 10000);
  bufferPowersOfBase.setSize(sizeBufferPowersOfBase);
  LargeIntegerUnsigned currentPower;
  LargeIntegerUnsigned remainder = *this;
  int numberOfRemainingDigits;
  while (!remainder.isEqualToZero()) {
    currentPower.makeOne();
    numberOfRemainingDigits = 0;
    int highestBufferIndex = - 1;
    bufferPowersOfBase.objects[0].makeOne();
    bool bufferFilled = false;
    while (remainder.isGreaterThanOrEqualTo(currentPower)) {
      numberOfRemainingDigits ++;
      highestBufferIndex ++;
      highestBufferIndex %= sizeBufferPowersOfBase;
      bufferPowersOfBase.objects[highestBufferIndex] = currentPower;
      if (highestBufferIndex == sizeBufferPowersOfBase - 1) {
        bufferFilled = true;
      }
      currentPower *= base;
    }
    int startIndex = highestBufferIndex;
    do {
      currentPower = bufferPowersOfBase.objects[highestBufferIndex];
      unsigned int digit = 0;
      while (remainder.isGreaterThanOrEqualTo(currentPower)) {
        digit ++;
        currentPower += bufferPowersOfBase[highestBufferIndex];
      }
      out << digit;
      numberOfRemainingDigits --;
      if (digit != 1) {
        bufferPowersOfBase[highestBufferIndex] *= digit;
      }
      remainder.subtractSmallerPositive(
        bufferPowersOfBase[highestBufferIndex]
      );
      highestBufferIndex --;
      if (highestBufferIndex == - 1) {
        highestBufferIndex = sizeBufferPowersOfBase - 1;
        if (!bufferFilled) {
          break;
        }
      }
    } while (highestBufferIndex != startIndex);
  }
  for (int i = 0; i < numberOfRemainingDigits; i ++) {
    out << "0";
  }
  output = out.str();
}

LargeIntegerUnsigned::LargeIntegerUnsigned(const std::string& input) {
  this->assignString(input);
}

LargeIntegerUnsigned::LargeIntegerUnsigned() {
  this->digits.setSize(1);
  this->digits[0] = 0;
}

LargeIntegerUnsigned::LargeIntegerUnsigned(unsigned int x) {
  this->assignShiftedUInt(x, 0);
}

LargeIntegerUnsigned::LargeIntegerUnsigned(const LargeIntegerUnsigned& x) {
  (*this) = x;
}

void LargeIntegerUnsigned::addShiftedUIntSmallerThanCarryOverBound(
  unsigned int x, int shift
) {
  if (!(x < LargeIntegerUnsigned::carryOverBound)) {
    global.fatal << "Digit too large. " << global.fatal;
  }
  while (x > 0) {
    if (shift >= this->digits.size) {
      int oldsize = this->digits.size;
      this->digits.setSize(shift + 1);
      for (int i = oldsize; i < this->digits.size; i ++) {
        this->digits[i] = 0;
      }
    }
    this->digits[shift] += x;
    if (this->digits[shift] >= LargeIntegerUnsigned::carryOverBound) {
      this->digits[shift] -= LargeIntegerUnsigned::carryOverBound;
      x = 1;
      shift ++;
    } else {
      x = 0;
    }
  }
}

unsigned int LargeIntegerUnsigned::logarithmBaseNCeiling(unsigned int base)
const {
  if (this->isEqualToZero()) {
    return 0;
  }
  if (base <= 1) {
    global.fatal
    << "Base of logarithm needs to be larger than one. "
    << global.fatal;
  }
  LargeIntegerUnsigned current;
  List<LargeIntegerUnsigned> baseRaisedTo2ToPowerIndex;
  List<unsigned int> powersOfTwo;
  current = base;
  baseRaisedTo2ToPowerIndex.addOnTop(current);
  powersOfTwo.addOnTop(1);
  while (true) {
    current *= current;
    if (current > *this) {
      break;
    }
    baseRaisedTo2ToPowerIndex.addOnTop(current);
    powersOfTwo.addOnTop(*powersOfTwo.lastObject() * 2);
  }
  unsigned int result = *powersOfTwo.lastObject();
  current = *baseRaisedTo2ToPowerIndex.lastObject();
  LargeIntegerUnsigned next;
  for (int i = baseRaisedTo2ToPowerIndex.size - 2; i >= 0; i --) {
    next = current * baseRaisedTo2ToPowerIndex[i];
    if (next > *this) {
      continue;
    }
    result += powersOfTwo[i];
    current = next;
  }
  return result;
}

void LargeIntegerUnsigned::assignUInt64(uint64_t x) {
  if (x == 0) {
    this->makeZero();
    return;
  }
  this->digits.setSize(0);
  while (x > 0) {
    uint64_t nextDigit = x % LargeIntegerUnsigned::carryOverBound;
    this->digits.addOnTop(static_cast<int>(nextDigit));
    x /= LargeIntegerUnsigned::carryOverBound;
  }
}

void LargeIntegerUnsigned::assignUnsignedInt(unsigned int x) {
  this->assignShiftedUInt(x, 0);
}

void LargeIntegerUnsigned::assignShiftedUInt(unsigned int x, int shift) {
  if (x == 0) {
    this->makeZero();
    return;
  }
  this->digits.initializeFillInObject(shift, 0);
  while (x != 0) {
    uint32_t remainder = x % LargeIntegerUnsigned::carryOverBound;
    this->digits.addOnTop(static_cast<uint32_t>(remainder));
    x = x / LargeIntegerUnsigned::carryOverBound;
  }
}

void LargeIntegerUnsigned::addNoFitSize(const LargeIntegerUnsigned& x) {
  MacroIncrementCounter(Rational::totalLargeAdditions);
  int oldsize = this->digits.size;
  this->digits.setSize(
    MathRoutines::maximum(this->digits.size, x.digits.size) + 1
  );
  for (int i = oldsize; i < this->digits.size; i ++) {
    this->digits[i] = 0;
  }
  int carryOver = 0;
  for (int i = 0; i < x.digits.size; i ++) {
    this->digits[i] += x.digits[i] + carryOver;
    if (this->digits[i] >= LargeIntegerUnsigned::carryOverBound) {
      this->digits[i] -= LargeIntegerUnsigned::carryOverBound;
      carryOver = 1;
    } else {
      carryOver = 0;
    }
  }
  if (carryOver == 0) {
    return;
  }
  for (int i = x.digits.size; i < this->digits.size; i ++) {
    this->digits[i] += 1;
    if (this->digits[i] >= LargeIntegerUnsigned::carryOverBound) {
      this->digits[i] -= LargeIntegerUnsigned::carryOverBound;
    } else {
      break;
    }
  }
}

void LargeIntegerUnsigned::operator+=(const LargeIntegerUnsigned& x) {
  this->addNoFitSize(x);
  this->fitSize();
}

LargeIntegerUnsigned LargeIntegerUnsigned::operator-(
  const LargeIntegerUnsigned& other
) const {
  LargeIntegerUnsigned result;
  result = *this;
  result.subtractSmallerPositive(other);
  return result;
}

std::string LargeIntegerUnsigned::toStringAbbreviate(
  FormatExpressions* format
) const {
  (void) format;
  std::string result = this->toString(format);
  if (result.size() > 100) {
    std::stringstream out;
    out
    << result.substr(0, 40)
    << "...("
    << (result.size() - 80)
    << " omitted)..."
    << result.substr(result.size() - 40);
    result = out.str();
  }
  return result;
}

const List<unsigned int>& LargeIntegerUnsigned::allPrimesSmallerThan15Bits() {
  if (LargeIntegerUnsigned::precomputedPrimesSmallerThan15Bits.size > 0) {
    return LargeIntegerUnsigned::precomputedPrimesSmallerThan15Bits;
  }
  LargeIntegerUnsigned::getPrimesEratosthenesSieve(
    32768, LargeIntegerUnsigned::precomputedPrimesSmallerThan15Bits
  );
  return LargeIntegerUnsigned::precomputedPrimesSmallerThan15Bits;
}

void LargeIntegerUnsigned::padWithZeroesToAtLeastNDigits(
  int desiredMinimumDigits
) {
  if (this->digits.size >= desiredMinimumDigits) {
    return;
  }
  int i = this->digits.size;
  this->digits.setSize(desiredMinimumDigits);
  for (; i < desiredMinimumDigits; i ++) {
    this->digits[i] = 0;
  }
}

void LargeIntegerUnsigned::multiplyByShiftedUInt(
  uint32_t x, int shift, LargeIntegerUnsigned& output
) const {
  LargeIntegerUnsigned converted;
  converted.assignShiftedUInt(x, shift);
  LargeIntegerUnsigned::multiply(*this, converted, output);
}

void LargeIntegerUnsigned::addLargeIntegerUnsignedShiftedTimesDigit(
  const LargeIntegerUnsigned& other, int digitShift, int constantTerm
) {
  if (
    constantTerm >= this->carryOverBound || (- constantTerm) <= (
      - this->carryOverBound
    )
  ) {
    global.fatal
    << "Digit: "
    << constantTerm
    << " is too large"
    << global.fatal;
  }
  LargeIntegerUnsigned multiplied;
  bool isAddition = constantTerm > 0;
  uint32_t absoluteValueScalar = isAddition ? constantTerm : - constantTerm;
  other.multiplyByShiftedUInt(absoluteValueScalar, digitShift, multiplied);
  if (isAddition) {
    *this += multiplied;
  } else {
    this->subtractSmallerPositive(multiplied);
  }
}

void LargeIntegerUnsigned::subtractSmallerPositive(
  const LargeIntegerUnsigned& x
) {
  if (&x == this) {
    LargeIntegerUnsigned copy = x;
    this->subtractSmallerPositive(copy);
    return;
  }
  if (x.digits.size > this->digits.size) {
    global.fatal
    << "Attempt to subtract larger unsinged from smaller: "
    << this->toString()
    << " - "
    << x.toString()
    << global.fatal;
  }
  uint32_t carryOver = 0;
  for (int i = 0; i < x.digits.size; i ++) {
    uint32_t nextDigit = x.digits[i] + carryOver;
    if (this->digits[i] < nextDigit) {
      this->digits[i] += LargeIntegerUnsigned::carryOverBound;
      this->digits[i] -= nextDigit;
      carryOver = 1;
    } else {
      this->digits[i] -= nextDigit;
      carryOver = 0;
    }
  }
  if (carryOver == 0) {
    this->fitSize();
    return;
  }
  for (int i = x.digits.size; i < this->digits.size; i ++) {
    if (this->digits[i] > 0) {
      this->digits[i] --;
      this->fitSize();
      return;
    } else {
      this->digits[i] = LargeIntegerUnsigned::carryOverBound - 1;
    }
  }
  global.fatal
  << "Subtraction from a large unsigned of "
  << x.toString()
  << " yields negative value. "
  << global.fatal;
}

void LargeIntegerUnsigned::multiplyByDigitByDigit(
  const LargeIntegerUnsigned& input, LargeIntegerUnsigned& output
) const {
  if (this == &output || &input == &output) {
    LargeIntegerUnsigned thisCopy = *this;
    LargeIntegerUnsigned xCopy = input;
    return thisCopy.multiplyByDigitByDigit(xCopy, output);
  }
  MacroIncrementCounter(Rational::totalLargeMultiplications);
  output.digits.setSize(input.digits.size + this->digits.size);
  for (int i = 0; i < output.digits.size; i ++) {
    output.digits[i] = 0;
  }
  unsigned long long numberOfCycles = 0;
  bool doReport = false;
  signed ticksPerReport = 1024;
  unsigned long long totalCycles = static_cast<unsigned long long>(
    this->digits.size
  ) *
  static_cast<unsigned long long>(input.digits.size);
  MemorySaving<ProgressReport> report1;
  MemorySaving<ProgressReport> report2;
  if (totalCycles >= static_cast<unsigned>(ticksPerReport)) {
    doReport = true;
    std::stringstream reportStream;
    reportStream
    << "<br>Large integer multiplication: product of integers:<br>\n"
    << this->toStringAbbreviate()
    << "<br>\n"
    << input.toStringAbbreviate();
    report1.getElement().report(reportStream.str());
    report2.getElement().ticksPerReport = ticksPerReport;
  }
  for (int i = 0; i < this->digits.size; i ++) {
    for (int j = 0; j < input.digits.size; j ++) {
      unsigned long long tempLong = this->digits[i];
      unsigned long long tempLong2 = input.digits[j];
      tempLong = tempLong * tempLong2;
      unsigned long long lowPart = tempLong %
      LargeIntegerUnsigned::carryOverBound;
      unsigned long long highPart = tempLong /
      LargeIntegerUnsigned::carryOverBound;
      output.addShiftedUIntSmallerThanCarryOverBound(
        static_cast<unsigned int>(lowPart), i + j
      );
      output.addShiftedUIntSmallerThanCarryOverBound(
        static_cast<unsigned int>(highPart), i + j + 1
      );
      if (doReport) {
        if (report2.getElement().tickAndWantReport()) {
          std::stringstream out;
          out
          << "<br>Crunching "
          << numberOfCycles
          << " out of "
          << totalCycles
          << " pairs of large integer ``digits'' = "
          << this->digits.size
          << " x "
          << input.digits.size
          << " digits (base "
          << LargeIntegerUnsigned::carryOverBound
          << ").";
          report2.getElement().report(out.str());
        }
      }
    }
  }
  output.fitSize();
}

void LargeIntegerUnsigned::karatsubaProductInternal(
  const LargeIntegerUnsigned& left,
  const LargeIntegerUnsigned& right,
  LargeIntegerUnsigned& output
) {
  if (left.isEqualToZero() || right.isEqualToZero()) {
    output.makeZero();
    return;
  }
  int leftDigits = left.digits.size;
  int rightDigits = right.digits.size;
  if (leftDigits < rightDigits) {
    LargeIntegerUnsigned::karatsubaProductInternal(right, left, output);
    return;
  }
  if (
    left.digits.size < LargeIntegerUnsigned::karatsubaIntegerBound ||
    right.digits.size < LargeIntegerUnsigned::karatsubaIntegerBound
  ) {
    left.multiplyByDigitByDigit(right, output);
    return;
  }
  int baseDigits = leftDigits % 2 == 0 ? leftDigits / 2 : (leftDigits + 1) / 2;
  LargeIntegerUnsigned leftHigh;
  LargeIntegerUnsigned leftLow;
  LargeIntegerUnsigned rightHigh;
  LargeIntegerUnsigned rightLow;
  left.digits.slice(baseDigits, baseDigits, leftHigh.digits);
  left.digits.slice(0, baseDigits, leftLow.digits);
  leftLow.fitSize();
  right.digits.slice(baseDigits, baseDigits, rightHigh.digits);
  right.digits.slice(0, baseDigits, rightLow.digits);
  rightLow.fitSize();
  if (leftHigh.digits.size == 0) {
    leftHigh.makeZero();
  }
  if (leftLow.digits.size == 0) {
    leftLow.makeZero();
  }
  if (rightHigh.digits.size == 0) {
    rightHigh.makeZero();
  }
  if (rightLow.digits.size == 0) {
    rightLow.makeZero();
  }
  // We have
  // left  = leftHigh *Base + leftLow
  // right = rightHigh*Base + rightLow
  // Let
  // leadingCoefficient = leftHigh*rightHigh
  // constantTerm = leftLow*rightLow
  // left * right = leadingCoefficient*Base^2 +
  //                (
  //                  (leftHigh+leftLow)(rightHigh+rightLow)
  //                   -leadingCoefficient - constantTerm
  //                )*Base + constantTerm
  //
  // The point of the algorithm is that the expression above involves
  // only three multiplications (rather than four).
  LargeIntegerUnsigned leadingCoefficient;
  LargeIntegerUnsigned::karatsubaProductInternal(
    leftHigh, rightHigh, leadingCoefficient
  );
  // Assign the constant term to output.
  LargeIntegerUnsigned::karatsubaProductInternal(leftLow, rightLow, output);
  LargeIntegerUnsigned leftDigitSum = leftHigh;
  leftDigitSum += leftLow;
  LargeIntegerUnsigned rightDigitSum = rightHigh;
  rightDigitSum += rightLow;
  LargeIntegerUnsigned middleCoefficient;
  LargeIntegerUnsigned::karatsubaProductInternal(
    leftDigitSum, rightDigitSum, middleCoefficient
  );
  middleCoefficient.subtractSmallerPositive(leadingCoefficient);
  // Here, output holds the constant term, add it.
  middleCoefficient.subtractSmallerPositive(output);
  int shift = baseDigits;
  for (int i = 0; i < middleCoefficient.digits.size; i ++) {
    output.addShiftedUIntSmallerThanCarryOverBound(
      middleCoefficient.digits[i], shift
    );
    shift ++;
  }
  shift = baseDigits * 2;
  for (int i = 0; i < leadingCoefficient.digits.size; i ++) {
    output.addShiftedUIntSmallerThanCarryOverBound(
      leadingCoefficient.digits[i], shift
    );
    shift ++;
  }
}

void LargeIntegerUnsigned::karatsubaProduct(
  const LargeIntegerUnsigned& left,
  const LargeIntegerUnsigned& right,
  LargeIntegerUnsigned& output
) {
  if (&left == &output) {
    LargeIntegerUnsigned leftCopy = left;
    if (&right == &output) {
      // The left, right and output references coincide;
      // we are squaring a number.
      LargeIntegerUnsigned::karatsubaProductInternal(
        leftCopy, leftCopy, output
      );
      return;
    }
    LargeIntegerUnsigned::karatsubaProductInternal(leftCopy, right, output);
    return;
  }
  if (&right == &output) {
    LargeIntegerUnsigned rightCopy = right;
    LargeIntegerUnsigned::karatsubaProductInternal(left, rightCopy, output);
    return;
  }
  LargeIntegerUnsigned::karatsubaProductInternal(left, right, output);
}

LargeIntegerUnsigned LargeIntegerUnsigned::operator%(
  const LargeIntegerUnsigned& other
) const {
  LargeIntegerUnsigned result;
  LargeIntegerUnsigned temp;
  this->divideWithRemainder(other, temp, result);
  return result;
}

int LargeIntegerUnsigned::getUnsignedIntValueTruncated() {
  return this->digits[0];
}

double LargeIntegerUnsigned::getDoubleValue() const {
  double result = 0;
  for (int i = this->digits.size - 1; i >= 0; i --) {
    result = result * LargeIntegerUnsigned::carryOverBound + this->digits[i];
  }
  return result;
}

LargeIntegerUnsigned LargeIntegerUnsigned::leastCommonMultiple(
  const LargeIntegerUnsigned& a, const LargeIntegerUnsigned& b
) {
  LargeIntegerUnsigned output;
  LargeIntegerUnsigned::leastCommonMultiple(a, b, output);
  return output;
}

LargeIntegerUnsigned LargeIntegerUnsigned::greatestCommonDivisor(
  const LargeIntegerUnsigned& a, const LargeIntegerUnsigned& b
) {
  LargeIntegerUnsigned output;
  LargeIntegerUnsigned::greatestCommonDivisor(a, b, output);
  return output;
}

void LargeIntegerUnsigned::greatestCommonDivisor(
  const LargeIntegerUnsigned& a,
  const LargeIntegerUnsigned& b,
  LargeIntegerUnsigned& output
) {
  MacroIncrementCounter(Rational::totalLargeGreatestCommonDivisors);
  LargeIntegerUnsigned dividend, divisor, remainder, temporary;
  dividend = a;
  divisor = b;
  while (!divisor.isEqualToZero()) {
    dividend.divideWithRemainder(divisor, temporary, remainder);
    dividend = divisor;
    divisor = remainder;
  }
  output = dividend;
}

void LargeIntegerUnsigned::fitSize() {
  int newSize = this->digits.size;
  for (int i = this->digits.size - 1; i >= 1; i --) {
    if (this->digits[i] == 0) {
      newSize --;
    } else {
      break;
    }
  }
  this->digits.setSize(newSize);
}

void LargeIntegerUnsigned::accountFactor(
  const LargeInteger& prime,
  List<LargeInteger>& outputPrimeFactors,
  List<int>& outputMultiplicities
) {
  if (outputPrimeFactors.size == 0) {
    outputPrimeFactors.addOnTop(prime);
    outputMultiplicities.addOnTop(1);
    return;
  }
  if ((*outputPrimeFactors.lastObject()).operator==(prime)) {
    (*outputMultiplicities.lastObject()) ++;
  } else {
    outputPrimeFactors.addOnTop(prime);
    outputMultiplicities.addOnTop(1);
  }
}

int LargeIntegerUnsigned::maximumDivisorToTryWhenFactoring(int desiredByUser)
const {
  int result = desiredByUser;
  if (result <= 0) {
    result = 100000;
  }
  if (*this < result) {
    if (*this < 100) {
      result = 10;
    } else if (*this < 1000) {
      result = 32;
    } else if (*this < 10000) {
      result = 100;
    } else {
      this->isIntegerFittingInInt(&result);
    }
  }
  if (result > 1000000000 || result < 0) {
    result = 1000000000;
  }
  return result;
}

bool LargeIntegerUnsigned::factor(
  List<LargeInteger>& outputFactors,
  List<int>& outputMultiplicites,
  int maximumDivisorToTry,
  int numberMillerRabinRuns,
  std::stringstream* commentsOnFailure
) const {
  STACK_TRACE("LargeIntegerUnsigned::factor");
  int maximumNumberOfDigits = 1000;
  if (this->digits.size > maximumNumberOfDigits) {
    if (commentsOnFailure != nullptr) {
      *commentsOnFailure
      << "Number has too many digits: maximum "
      << maximumNumberOfDigits
      << " digits accepted for factorization attempt. ";
    }
    return false;
  }
  if (this->isEqualToZero()) {
    global.fatal << "Factoring zero is forbidden. " << global.fatal;
  }
  LargeIntegerUnsigned toBeFactored = *this;
  outputFactors.setSize(0);
  outputMultiplicites.setSize(0);
  maximumDivisorToTry =
  this->maximumDivisorToTryWhenFactoring(maximumDivisorToTry);
  List<bool> sieve;
  sieve.initializeFillInObject(maximumDivisorToTry + 1, true);
  for (int i = 2; i <= maximumDivisorToTry; i ++) {
    if (!sieve[i]) {
      continue;
    }
    // LargeIntUnsigned current = toBeFactored % i;
    unsigned candidate = static_cast<unsigned>(i);
    while (toBeFactored % candidate == 0) {
      this->accountFactor(i, outputFactors, outputMultiplicites);
      toBeFactored /= candidate;
    }
    for (int j = i; j <= maximumDivisorToTry; j += i) {
      sieve[j] = false;
    }
  }
  if (toBeFactored > 1) {
    this->accountFactor(toBeFactored, outputFactors, outputMultiplicites);
    if (
      !toBeFactored.isPossiblyPrimeMillerRabin(numberMillerRabinRuns, nullptr)
    ) {
      if (commentsOnFailure != nullptr) {
        *commentsOnFailure
        << "The largest remaining factor "
        << toBeFactored
        << " is known to be composite (Miller-Rabin test) "
        << "but I could not factor it. "
        << "I checked all factors smaller than or equal to: "
        << maximumDivisorToTry
        << ". ";
      }
      return false;
    }
  }
  return true;
}

void LargeIntegerUnsigned::leastCommonMultiple(
  const LargeIntegerUnsigned& a,
  const LargeIntegerUnsigned& b,
  LargeIntegerUnsigned& output
) {
  LargeIntegerUnsigned divisor;
  LargeIntegerUnsigned product;
  if (a.isEqualToZero() || b.isEqualToZero()) {
    global.fatal
    << "Call lcm on zero elements is not allowed. "
    << global.fatal;
  }
  LargeIntegerUnsigned::greatestCommonDivisor(a, b, divisor);
  LargeIntegerUnsigned::multiply(a, b, product);
  output = product;
  output.divideWithRemainder(divisor, output, product);
  if (output.isEqualToZero()) {
    global.fatal
    << "Least common multiple not allowed to be zero. "
    << global.fatal;
  }
}

void LargeIntegerUnsigned::operator=(const LargeIntegerUnsigned& x) {
  this->digits = x.digits;
}

void LargeIntegerUnsigned::operator=(unsigned int x) {
  this->assignShiftedUInt(x, 0);
}

unsigned int LargeIntegerUnsigned::hashFunction() const {
  int j = 0;
  unsigned int result = 0;
  for (int i = 0; i < this->digits.size; i ++) {
    result += static_cast<unsigned>(this->digits[i]) *
    HashConstants::getConstantIncrementCounter(j);
  }
  return result;
}

bool LargeIntegerUnsigned::isPositive() const {
  return this->digits.size > 1 || this->digits[0] > 0;
}

bool LargeIntegerUnsigned::isEqualToOne() const {
  return this->digits.size == 1 && this->digits[0] == 1;
}

bool LargeIntegerUnsigned::isEqualToZero() const {
  return this->digits.size == 1 && this->digits[0] == 0;
}

void LargeIntegerUnsigned::assignFactorial(unsigned int x) {
  this->makeOne();
  List<unsigned int> primesBelowX;
  LargeIntegerUnsigned::getPrimesEratosthenesSieve(x, primesBelowX);
  LargeIntegerUnsigned integerConverter;
  LargeIntegerUnsigned one;
  one.makeOne();
  for (int i = 0; i < primesBelowX.size; i ++) {
    unsigned int prime = primesBelowX.objects[i];
    unsigned int powerOfThePrime = 0;
    unsigned int currentPower = prime;
    do {
      powerOfThePrime += x / currentPower;
      currentPower *= prime;
    } while (currentPower <= x);
    integerConverter.assignShiftedUInt(prime, 0);
    MathRoutines::raiseToPower(integerConverter, powerOfThePrime, one);
    *this *= integerConverter;
  }
}

bool LargeInteger::isEven() const {
  return this->value.isEven();
}

void LargeInteger::writeToFile(std::fstream& output) {
  std::string currentString;
  this->toString(currentString);
  output << currentString;
}

void LargeInteger::readFromFile(std::fstream& input) {
  std::string currentString;
  input >> currentString;
  this->assignString(currentString);
}

void LargeInteger::assignString(const std::string& input) {
  bool success = this->assignStringFailureAllowed(input, nullptr);
  if (!success) {
    global.fatal
    << "LargeInt::assignString is not allowed to fail."
    << global.fatal;
  }
}

bool LargeInteger::assignStringFailureAllowed(
  const std::string& input, std::stringstream* commentsOnFailure
) {
  if (input.size() == 0) {
    if (commentsOnFailure != nullptr) {
      *commentsOnFailure << "Empty string is not interpretted as zero. ";
    }
    return false;
  }
  this->makeZero();
  unsigned int startingIndex = 0;
  if (input[0] == '-') {
    startingIndex = 1;
  }
  for (unsigned int i = startingIndex; i < input.size(); i ++) {
    int x = input[i] - '0';
    if (x < 0 || x > 9) {
      if (commentsOnFailure != nullptr) {
        *commentsOnFailure
        << "Encountered a digit character not between 0 and 9. ";
      }
      return false;
    }
    if (i > startingIndex) {
      this->value *= 10;
    }
    this->value += static_cast<unsigned>(x);
  }
  if (!this->isEqualToZero()) {
    if (input[0] == '-') {
      this->sign = - 1;
    }
  }
  return true;
}

void LargeInteger::raiseToPower(int power) {
  MathRoutines::raiseToPower(*this, power, LargeInteger(1));
}

bool LargeInteger::isIntegerFittingInInt(int* whichInt) const {
  if (!this->value.isIntegerFittingInInt(whichInt)) {
    return false;
  }
  if (whichInt != nullptr) {
    *whichInt *= this->sign;
  }
  return true;
}

void LargeInteger::multiplyByInt(int x) {
  LargeInteger converter;
  converter.assignInteger(x);
  *this *= converter;
}

LargeInteger LargeInteger::zero() {
  return LargeInteger::zeroStatic();
}

LargeInteger LargeInteger::zeroStatic() {
  LargeInteger result;
  return result;
}

bool LargeInteger::tryIsPower(
  bool& outputIsPower, LargeInteger& outputBase, int& outputPower
) const {
  if (this->sign == - 1) {
    return false;
  }
  return this->value.tryIsPower(outputIsPower, outputBase, outputPower);
}

bool LargeInteger::operator==(const LargeInteger& x) const {
  if (x.sign != this->sign) {
    if (x.isEqualToZero() && this->isEqualToZero()) {
      return true;
    } else {
      return false;
    }
  }
  return this->value == x.value;
}

bool LargeInteger::checkConsistensy() {
  if (this->sign != - 1 && this->sign != 1) {
    return false;
  }
  for (int i = 0; i < this->value.digits.size; i ++) {
    if (this->value.digits[i] >= LargeIntegerUnsigned::carryOverBound) {
      return false;
    }
  }
  return true;
}

double LargeInteger::getDoubleValue() const {
  return this->sign * this->value.getDoubleValue();
}

void LargeInteger::toString(std::string& output) const {
  std::stringstream out;
  if (this->isEqualToZero()) {
    output.assign("0");
    return;
  }
  if (this->sign == - 1) {
    out << "-";
  }
  std::string currentString;
  this->value.toString(currentString);
  out << currentString;
  output = out.str();
}

void LargeInteger::computeFormattingProperties(
  const FormatExpressions* format,
  MathExpressionFormattingProperties* outputProperties
) const {
  (void) format;
  if (outputProperties == nullptr) {
    return;
  }
  outputProperties->endsWithDigit = true;
  if (this->sign == - 1) {
    outputProperties->startsWithMinus = true;
    outputProperties->startsWithDigit = false;
    if (this->value.isEqualToOne()) {
      outputProperties->isNegativeOne = true;
    }
  } else {
    outputProperties->startsWithDigit = true;
  }
  outputProperties->isOne = this->isEqualToOne();
  outputProperties->needsParenthesesForMultiplicationOnTheRight = false;
  outputProperties->needsParenthesesWhenLastAndMultipliedOnTheLeft = true;
}

std::string LargeInteger::toMathML(
  const FormatExpressions* format,
  MathExpressionFormattingProperties* outputProperties
) const {
  this->computeFormattingProperties(format, outputProperties);
  if (this->isEqualToZero()) {
    return "<mn>0</mn>";
  }
  bool canOmitMRow = format ==
  nullptr ? false : format->flagCanOmitHorizontalRowWrapper;
  std::stringstream out;
  if (this->sign == - 1) {
    if (!canOmitMRow) {
      out << "<mrow>";
    }
    out << MathML::negativeSign;
  }
  out << this->value.toMathML();
  if (this->sign == - 1 && !canOmitMRow) {
    out << "</mrow>";
  }
  return out.str();
}

void LargeInteger::assignUInt64(uint64_t x) {
  this->sign = 1;
  this->value.assignUInt64(x);
}

void LargeInteger::assignInt64(int64_t x) {
  this->sign = 1;
  if (x < 0) {
    this->sign = - 1;
    x = - x;
  }
  this->value.assignUInt64(static_cast<uint64_t>(x));
}

void LargeInteger::assignInteger(int x) {
  if (x == 0) {
    this->makeZero();
    return;
  }
  this->sign = 1;
  if (x < 0) {
    this->sign = - 1;
    x = - x;
  }
  this->value.assignShiftedUInt(static_cast<unsigned int>(x), 0);
}

bool LargeInteger::getDivisors(List<int>& output, bool includeNegative) {
  if (this->value.digits.size > 1) {
    return false;
  }
  int val = this->value.digits[0];
  if (val > 50000) {
    return false;
  }
  output.setSize(0);
  for (int i = 1; i <= val; i ++) {
    if (val % i == 0) {
      output.addOnTop(i);
      if (includeNegative) {
        output.addOnTop(- i);
      }
    }
  }
  return true;
}

void LargeInteger::addLargeIntUnsigned(const LargeIntegerUnsigned& x) {
  if (this->sign == 1) {
    this->value += x;
    return;
  }
  if (this->value.isGreaterThanOrEqualTo(x)) {
    this->value.subtractSmallerPositive(x);
  } else {
    LargeIntegerUnsigned converted = x;
    converted.subtractSmallerPositive(this->value);
    this->value = converted;
    this->sign = 1;
  }
}

void LargeInteger::operator+=(const LargeInteger& x) {
  if (this->sign == x.sign) {
    this->value += x.value;
  } else {
    if (this->value.isGreaterThanOrEqualTo(x.value)) {
      this->value.subtractSmallerPositive(x.value);
    } else {
      LargeIntegerUnsigned converted = this->value;
      this->value = x.value;
      this->value.subtractSmallerPositive(converted);
      this->sign = x.sign;
    }
  }
}

void LargeInteger::makeZero() {
  this->value.makeZero();
  this->sign = 1;
}

void LargeInteger::operator=(const Rational& other) {
  if (!other.isInteger(this)) {
    global.fatal
    << "Attempt to convert implicitly rational number "
    << other.toString()
    << " to integer is not possible as the Rational number is not integral. "
    << global.fatal;
  }
}

void LargeInteger::operator=(const LargeInteger& x) {
  this->sign = x.sign;
  this->value = x.value;
}

LargeInteger LargeInteger::operator/(int x) const {
  LargeInteger result;
  LargeIntegerUnsigned remainder;
  LargeIntegerUnsigned xShifted;
  int absoluteValueOfX = x;
  signed char signX = 1;
  if (x < 0) {
    signX = - 1;
    absoluteValueOfX = - absoluteValueOfX;
  }
  xShifted.assignShiftedUInt(static_cast<unsigned>(absoluteValueOfX), 0);
  this->value.divideWithRemainder(xShifted, result.value, remainder);
  result.sign = this->sign * signX;
  return result;
}

LargeInteger LargeInteger::operator/(LargeInteger& x) const {
  LargeInteger result;
  LargeInteger remainder;
  this->value.divideWithRemainder(x.value, result.value, remainder.value);
  result.sign = this->sign * x.sign;
  if (!result.checkConsistensy()) {
    global.fatal << "Large integer corrupt. " << global.fatal;
  }
  return result;
}

int LargeInteger::operator%(int x) {
  if (x <= 0) {
    global.fatal << "Bad mod operator output. " << global.fatal;
  }
  LargeIntegerUnsigned result;
  LargeIntegerUnsigned remainder;
  LargeIntegerUnsigned xShifted;
  if (x < 0) {
    x = - x;
  }
  xShifted.assignShiftedUInt(static_cast<unsigned>(x), 0);
  this->value.divideWithRemainder(xShifted, result, remainder);
  if (remainder.digits.size == 0) {
    return 0;
  } else {
    if (this->sign == - 1) {
      return x - remainder.digits[0];
    } else {
      return remainder.digits[0];
    }
  }
}

int Rational::floorIfSmall() {
  if (this->extended == nullptr) {
    if (numeratorShort < 0) {
      if (denominatorShort != 1) {
        return (this->numeratorShort / this->denominatorShort) - 1;
      } else {
        return this->numeratorShort / this->denominatorShort;
      }
    } else {
      return this->numeratorShort / this->denominatorShort;
    }
  }
  global.fatal << "This piece of code should not be reached. " << global.fatal;
  return - 1;
}

void Rational::writeToFile(std::fstream& output) {
  output << this->toString();
}

void Rational::raiseToPower(int x) {
  if (x < 0) {
    x = - x;
    this->invert();
  }
  LargeInteger numeratorBuffer = this->getNumerator();
  LargeIntegerUnsigned one;
  one.makeOne();
  MathRoutines::raiseToPower(numeratorBuffer.value, x, one);
  LargeIntegerUnsigned denominatorBuffer = this->getDenominator();
  MathRoutines::raiseToPower(denominatorBuffer, x, one);
  char sign = (this->isPositive() || x % 2 == 0) ? 1 : - 1;
  this->allocateExtended();
  this->extended->numerator.sign = sign;
  this->extended->denominator = denominatorBuffer;
  this->extended->numerator.value = numeratorBuffer.value;
  this->shrinkExtendedPartIfPossible();
}

void Rational::invert() {
  if (this->extended == nullptr) {
    int denominatorInteger = this->denominatorShort;
    if (denominatorInteger <= 0) {
      global.fatal
      << "Denominator not allowed to be negative. "
      << global.fatal;
    }
    if (this->numeratorShort < 0) {
      this->denominatorShort = - this->numeratorShort;
      this->numeratorShort = - denominatorInteger;
    } else {
      this->denominatorShort = this->numeratorShort;
      this->numeratorShort = denominatorInteger;
    }
    return;
  }
  MathRoutines::swap(
    this->extended->denominator, this->extended->numerator.value
  );
}

void Rational::readFromFile(std::istream& input) {
  std::string currentString;
  input >> currentString;
  this->assignString(currentString);
}

void Rational::multiplyByInteger(int x) {
  Rational coefficient;
  coefficient.assignInteger(x);
  this->multiplyBy(coefficient);
}

void Rational::multiplyBy(const Rational& r) {
  if (r.extended == nullptr && this->extended == nullptr) {
    if (this->tryToMultiplyQuickly(r.numeratorShort, r.denominatorShort)) {
      return;
    }
  }
  this->initializeExtendedFromShortIfNeeded();
  if (r.extended != nullptr) {
    this->extended->numerator *= r.extended->numerator;
    this->extended->denominator *= r.extended->denominator;
  } else {
    this->extended->numerator.multiplyByInt(r.numeratorShort);
    this->extended->denominator.multiplyByUInt(
      static_cast<unsigned int>(r.denominatorShort)
    );
  }
  this->simplify();
}

Rational operator/(int left, const Rational& right) {
  Rational result = left;
  result /= right;
  return result;
}

Rational operator-(const Rational& argument) {
  Rational result;
  result.assign(argument);
  result.negate();
  return result;
}

void Rational::multiplyByLargeInteger(LargeInteger& x) {
  this->initializeExtendedFromShortIfNeeded();
  this->extended->numerator *= x;
  this->simplify();
}

void Rational::multiplyByLargeIntUnsigned(LargeIntegerUnsigned& x) {
  this->initializeExtendedFromShortIfNeeded();
  this->extended->numerator.value.multiplyBy(x);
  this->simplify();
}

void Rational::divideBy(const Rational& r) {
  if (this == &r) {
    this->makeOne();
    return;
  }
  Rational inverted = r;
  inverted.invert();
  this->operator*=(inverted);
}

Rational Rational::operator/(const Rational& right) const {
  Rational result;
  result.assign(*this);
  result.divideBy(right);
  return result;
}

Rational Rational::operator*(const Rational& right) const {
  Rational result;
  result.assign(*this);
  result.multiplyBy(right);
  return result;
}

Rational Rational::operator+(const Rational& right) const {
  Rational result;
  result.assign(*this);
  result += right;
  return result;
}

Rational Rational::operator-(const Rational& right) const {
  Rational result;
  result.assign(*this);
  result -= right;
  return result;
}

void Rational::assign(const Rational& r) {
  this->numeratorShort = r.numeratorShort;
  this->denominatorShort = r.denominatorShort;
  if (r.extended == nullptr) {
    if (this->extended == nullptr) {
      return;
    }
    this->freeExtended();
    return;
  }
  this->initializeExtendedFromShortIfNeeded();
  this->extended->numerator = r.extended->numerator;
  this->extended->denominator = r.extended->denominator;
}

Rational Rational::floor() const {
  Rational result = *this;
  result.assignFloor();
  return result;
}

Rational Rational::fractionalValue() const {
  Rational result = *this;
  result.assignFractionalValue();
  return result;
}

void Rational::assignFractionalValue() {
  if (this->extended == nullptr) {
    if (this->numeratorShort == 0) {
      return;
    }
    if (this->denominatorShort == 1) {
      this->numeratorShort = 0;
      this->denominatorShort = 1;
      return;
    }
    this->numeratorShort = this->numeratorShort % this->denominatorShort;
    if (this->numeratorShort < 0) {
      this->numeratorShort += this->denominatorShort;
    }
    return;
  }
  if (this->isEqualToZero()) {
    return;
  }
  if (this->extended->denominator.isEqualToOne()) {
    this->makeZero();
    return;
  }
  LargeIntegerUnsigned newNumerator;
  LargeIntegerUnsigned quotient;
  this->extended->numerator.value.divideWithRemainder(
    this->extended->denominator, quotient, newNumerator
  );
  this->extended->numerator.value = newNumerator;
  if (this->extended->numerator.isNegative()) {
    this->extended->numerator.addLargeIntUnsigned(
      this->extended->denominator
    );
  }
  if (!this->extended->numerator.isPositiveOrZero()) {
    global.fatal << "Numerator must not be negative. " << global.fatal;
  }
  this->simplify();
}

void Rational::assignLargeIntUnsigned(const LargeIntegerUnsigned& other) {
  LargeInteger converter;
  converter.assignLargeIntUnsigned(other);
  this->assignLargeInteger(converter);
}

void Rational::assignLargeInteger(const LargeInteger& other) {
  if (this->extended == nullptr) {
    this->extended = new LargeRationalExtended;
#ifdef AllocationLimitsSafeguard
    GlobalStatistics::globalPointerCounter ++;
    GlobalStatistics::checkPointerCounters();
#endif
  }
  this->extended->numerator = other;
  this->extended->denominator.makeOne();
  this->shrinkExtendedPartIfPossible();
}

void Rational::addInteger(int x) {
  Rational toAdd;
  toAdd.assignNumeratorAndDenominator(x, 1);
  this->operator+=(toAdd);
}

bool Rational::isGreaterThan(const Rational& r) const {
  Rational other;
  other.assign(*this);
  other.subtract(r);
  return other.isPositive();
}

void Rational::subtract(const Rational& r) {
  Rational negated;
  negated.assign(r);
  negated.negate();
  this->operator+=(negated);
}

bool Rational::getSquareRootIfRational(Rational& output) const {
  if (*this < 0) {
    return false;
  }
  LargeInteger numeratorLarge = this->getNumerator();
  LargeIntegerUnsigned denominatorLarge = this->getDenominator();
  List<LargeInteger> primeFactorsNumerator;
  List<LargeInteger> primeFactorsDenominator;
  List<int> multiplicitiesNumerator;
  List<int> multiplicitiesDenominator;
  if (
    !numeratorLarge.value.factor(
      primeFactorsNumerator, multiplicitiesNumerator, 0, 3, nullptr
    )
  ) {
    return false;
  }
  if (
    !denominatorLarge.factor(
      primeFactorsDenominator, multiplicitiesDenominator, 0, 3, nullptr
    )
  ) {
    return false;
  }
  output = 1;
  Rational currentFactor;
  for (int i = 0; i < primeFactorsNumerator.size; i ++) {
    if (multiplicitiesNumerator[i] % 2 != 0) {
      return false;
    }
    currentFactor = primeFactorsNumerator[i];
    int currentMultiplicity = multiplicitiesNumerator[i];
    currentFactor.raiseToPower(currentMultiplicity / 2);
    output *= currentFactor;
  }
  for (int i = 0; i < primeFactorsDenominator.size; i ++) {
    if (multiplicitiesDenominator[i] % 2 != 0) {
      return false;
    }
    currentFactor = primeFactorsDenominator[i];
    int currentMultiplicity = multiplicitiesDenominator[i];
    currentFactor.raiseToPower(currentMultiplicity / 2);
    output /= currentFactor;
  }
  return true;
}

bool Rational::tryToAddQuickly(int otherNumerator, int otherDenominator) {
  int otherNumeratorAbsoluteValue = 0;
  int thisNumeratorAbsoluteValue = 0;
  if (this->denominatorShort <= 0 || otherDenominator <= 0) {
    global.fatal
    << "Try to add corrupt rational number(s) with denominators "
    << this->denominatorShort
    << " and "
    << otherDenominator
    << ". The cause of the error should be in some of the calling functions. "
    << global.fatal;
  }
  if (otherNumerator < 0) {
    otherNumeratorAbsoluteValue = - otherNumerator;
  } else {
    otherNumeratorAbsoluteValue = otherNumerator;
  }
  if (this->numeratorShort < 0) {
    thisNumeratorAbsoluteValue = - this->numeratorShort;
  } else {
    thisNumeratorAbsoluteValue = this->numeratorShort;
  }
  if (
    this->extended != nullptr ||
    thisNumeratorAbsoluteValue >=
    LargeIntegerUnsigned::squareRootOfCarryOverBound ||
    this->denominatorShort >= LargeIntegerUnsigned::squareRootOfCarryOverBound
    ||
    otherNumeratorAbsoluteValue >=
    LargeIntegerUnsigned::squareRootOfCarryOverBound ||
    otherDenominator >= LargeIntegerUnsigned::squareRootOfCarryOverBound
  ) {
    return false;
  }
  int n =
  this->numeratorShort * otherDenominator +
  this->denominatorShort * otherNumerator;
  int d = this->denominatorShort * otherDenominator;
  if (n == 0) {
    this->numeratorShort = 0;
    this->denominatorShort = 1;
    MacroIncrementCounter(Rational::totalSmallAdditions);
    return true;
  }
  int commonDivisor = 0;
  if (n > 0) {
    commonDivisor = Rational::greatestCommonDivisor(n, d);
  } else {
    commonDivisor = Rational::greatestCommonDivisor(- n, d);
  }
  this->numeratorShort = n / commonDivisor;
  this->denominatorShort = d / commonDivisor;
  MacroIncrementCounter(Rational::totalSmallAdditions);
  return true;
}

bool Rational::tryToMultiplyQuickly(int otherNumerator, int otherDenominator) {
  int otherNumeratorAbsoluteValue;
  int thisNumeratorAbsoluteValue;
  if (this->denominatorShort <= 0 || otherDenominator <= 0) {
    if (denominatorShort == 0 || otherDenominator == 0) {
      global.fatal << "Division by zero. ";
    } else {
      global.fatal
      << "During rational number multiplication: "
      << "corrupt rational number denominator. ";
    }
    global.fatal << global.fatal;
  }
  if (otherNumerator < 0) {
    otherNumeratorAbsoluteValue = - otherNumerator;
  } else {
    otherNumeratorAbsoluteValue = otherNumerator;
  }
  if (this->numeratorShort < 0) {
    thisNumeratorAbsoluteValue = - this->numeratorShort;
  } else {
    thisNumeratorAbsoluteValue = this->numeratorShort;
  }
  if (
    this->extended != nullptr ||
    thisNumeratorAbsoluteValue >=
    LargeIntegerUnsigned::squareRootOfCarryOverBound ||
    this->denominatorShort >= LargeIntegerUnsigned::squareRootOfCarryOverBound
    ||
    otherNumeratorAbsoluteValue >=
    LargeIntegerUnsigned::squareRootOfCarryOverBound ||
    otherDenominator >= LargeIntegerUnsigned::squareRootOfCarryOverBound
  ) {
    return false;
  }
  int n = this->numeratorShort * otherNumerator;
  int d = this->denominatorShort * otherDenominator;
  if (n == 0) {
    this->numeratorShort = 0;
    this->denominatorShort = 1;
  } else {
    int divisor = 0;
    if (n > 0) {
      divisor = Rational::greatestCommonDivisor(n, d);
    } else {
      divisor = Rational::greatestCommonDivisor(- n, d);
    }
    this->numeratorShort = n / static_cast<signed int>(divisor);
    this->denominatorShort = d / divisor;
  }
  MacroIncrementCounter(Rational::totalSmallMultiplications);
  return true;
}

Rational Rational::scaleNoSignChange(List<Rational>& inputOutput) {
  if (inputOutput.size == 0) {
    return 1;
  }
  LargeIntegerUnsigned denominatorLeastCommonMultiple =
  inputOutput[0].getDenominator();
  LargeIntegerUnsigned numeratorGreatestCommonDivisor =
  inputOutput[0].getNumerator().value;
  for (int i = 1; i < inputOutput.size; i ++) {
    LargeIntegerUnsigned::leastCommonMultiple(
      denominatorLeastCommonMultiple,
      inputOutput[i].getDenominator(),
      denominatorLeastCommonMultiple
    );
    LargeIntegerUnsigned::greatestCommonDivisor(
      numeratorGreatestCommonDivisor,
      inputOutput[i].getNumerator().value,
      numeratorGreatestCommonDivisor
    );
  }
  Rational result = denominatorLeastCommonMultiple;
  result /= numeratorGreatestCommonDivisor;
  for (int i = 0; i < inputOutput.size; i ++) {
    inputOutput[i] *= result;
  }
  return result;
}

Rational Rational::scaleNormalizeIndex(
  List<Rational>& inputOutput, int indexNonZeroEntry
) {
  Rational result = Rational::scaleNoSignChange(inputOutput);
  if (inputOutput[indexNonZeroEntry] > 0) {
    return result;
  }
  result *= - 1;
  for (int i = 0; i < inputOutput.size; i ++) {
    inputOutput[i].negate();
  }
  return result;
}

LargeIntegerUnsigned Rational::getDenominator() const {
  LargeIntegerUnsigned result;
  if (this->extended == nullptr) {
    unsigned int shifted = static_cast<unsigned int>(this->denominatorShort);
    result.assignShiftedUInt(shifted, 0);
  } else {
    result = this->extended->denominator;
  }
  return result;
}

bool Rational::beginsWithMinus() {
  return this->isNegative();
}

LargeInteger Rational::getNumerator() const {
  LargeInteger result;
  if (this->extended == nullptr) {
    if (this->numeratorShort < 0) {
      result.value.assignShiftedUInt(
        static_cast<unsigned int>(- this->numeratorShort), 0
      );
    } else {
      result.value.assignShiftedUInt(
        static_cast<unsigned int>(this->numeratorShort), 0
      );
    }
  } else {
    result.value = this->extended->numerator.value;
  }
  result.sign = 1;
  if (this->isNegative()) {
    result.sign = - 1;
  }
  return result;
}

const Rational& Rational::getComplexConjugate() const {
  return *this;
}

bool Rational::getPrimeFactorsAbsoluteValue(
  List<LargeInteger>& numeratorPrimeFactors,
  List<int>& numeratorMultiplicities,
  List<LargeInteger>& denominatorPrimeFactors,
  List<int>& denominatorMultiplicities
) {
  STACK_TRACE("Rational::getPrimeFactorsAbsoluteValue");
  if (
    !this->getNumerator().value.factor(
      numeratorPrimeFactors, numeratorMultiplicities, 0, 3, nullptr
    )
  ) {
    return false;
  }
  return
  this->getDenominator().factor(
    denominatorPrimeFactors, denominatorMultiplicities, 0, 3, nullptr
  );
}

void Rational::assignInteger(int x) {
  this->freeExtended();
  this->denominatorShort = 1;
  this->numeratorShort = x;
}

bool Rational::shrinkExtendedPartIfPossible() {
  if (this->extended == nullptr) {
    return true;
  }
  if (
    this->extended->numerator.value.digits.size > 1 ||
    this->extended->denominator.digits.size > 1 ||
    this->extended->numerator.value.digits[0] >=
    LargeIntegerUnsigned::squareRootOfCarryOverBound ||
    this->extended->denominator.digits[0] >=
    LargeIntegerUnsigned::squareRootOfCarryOverBound
  ) {
    return false;
  }
  this->numeratorShort = this->extended->numerator.getIntValueTruncated();
  this->denominatorShort =
  this->extended->denominator.getUnsignedIntValueTruncated();
  this->freeExtended();
  return true;
}

Rational Rational::factorial(int n) {
  if (n < 0) {
    global.fatal
    << "Take factorial of the negative number "
    << n
    << ". "
    << global.fatal;
    return 0;
  }
  LargeIntegerUnsigned result;
  result.assignFactorial(static_cast<unsigned int>(n));
  Rational answer;
  answer = result;
  return answer;
}

Rational Rational::twoToTheNth(int n) {
  Rational result = 1;
  if (n >= 0) {
    for (int i = 0; i < n; i ++) {
      result.multiplyByInteger(2);
    }
  } else {
    for (int i = 0; i > n; i --) {
      result.divideByInteger(2);
    }
  }
  return result;
}

Rational Rational::nChooseK(const Rational& n, int k) {
  Rational result;
  result.makeOne();
  for (int i = 0; i < k; i ++) {
    result *= n - i;
    result.divideByInteger(i + 1);
  }
  return result;
}

Rational Rational::nToTheKth(int n, int k) {
  Rational result = n;
  result.raiseToPower(k);
  return result;
}

bool Rational::isInteger(LargeInteger* whichInteger) const {
  bool result = false;
  if (this->extended == nullptr) {
    result = (this->denominatorShort == 1);
    if (whichInteger != nullptr) {
      *whichInteger = this->numeratorShort;
    }
  } else {
    if (this->extended->denominator.isEqualToOne()) {
      result = true;
      if (whichInteger != nullptr) {
        *whichInteger = this->extended->numerator;
      }
    }
  }
  return result;
}

bool MathRoutines::isInteger(Rational x) {
  return x.isInteger();
}

template < >
bool Rational::toBuiltInTypeFailureAllowed(int16_t& output) const {
  int integerValue = 0;
  if (!this->isIntegerFittingInInt(&integerValue)) {
    return false;
  }
  if (integerValue > 32767 || integerValue < - 32767) {
    return false;
  }
  output = static_cast<int16_t>(integerValue);
  return true;
}

template < >
void Rational::toBuiltInType(int16_t& output) const {
  int integerValue = 0;
  if (!this->isIntegerFittingInInt(&integerValue)) {
    global.fatal
    << "Rational::toBuiltInType int16_t called on "
    << this->toString()
    << " is not allowed to fail. "
    << global.fatal;
  }
  if (integerValue > 32767 || integerValue < - 32767) {
    global.fatal
    << "Rational::toBuiltInType int16_t called on a value out of range: "
    << integerValue
    << ". "
    << global.fatal;
  }
  output = static_cast<int16_t>(integerValue);
}

template < >
void Rational::toBuiltInType(char& output) const {
  int integerValue = 0;
  if (!this->isIntegerFittingInInt(&integerValue)) {
    global.fatal
    << "Rational::toBuiltInType char called on "
    << this->toString()
    << " is not allowed to fail. "
    << global.fatal;
  }
  if (integerValue > 127 || integerValue < - 127) {
    global.fatal
    << "Rational::toBuiltInType char called on a value out of range: "
    << integerValue
    << ". "
    << global.fatal;
  }
  output = static_cast<char>(integerValue);
}

double Rational::getDoubleValue() const {
  if (this->extended == nullptr) {
    return
    static_cast<double>(this->numeratorShort) / static_cast<double>(
      this->denominatorShort
    );
  } else {
    return
    this->extended->numerator.getDoubleValue() /
    this->extended->denominator.getDoubleValue();
  }
}

void Rational::simplify() {
  if (this->extended == nullptr) {
    if (this->numeratorShort == 0) {
      this->denominatorShort = 1;
    } else {
      if (this->denominatorShort == 1) {
        return;
      }
      int currentGreatestCommonDivisor;
      if (this->numeratorShort > 0) {
        currentGreatestCommonDivisor =
        this->greatestCommonDivisor(
          this->numeratorShort, this->denominatorShort
        );
      } else {
        currentGreatestCommonDivisor =
        this->greatestCommonDivisor(
          - this->numeratorShort, this->denominatorShort
        );
      }
      this->numeratorShort /= currentGreatestCommonDivisor;
      this->denominatorShort /= currentGreatestCommonDivisor;
    }
    return;
  }
  if (this->extended->numerator.isEqualToZero()) {
    this->makeZero();
    return;
  }
  if (!this->extended->denominator.isEqualToOne()) {
    LargeIntegerUnsigned denominatorGreatestCommonDivisor;
    LargeIntegerUnsigned::greatestCommonDivisor(
      this->extended->denominator,
      this->extended->numerator.value,
      denominatorGreatestCommonDivisor
    );
    LargeIntegerUnsigned numeratorGreatestCommonDivisor;
    this->extended->denominator.divideWithRemainder(
      denominatorGreatestCommonDivisor,
      this->extended->denominator,
      numeratorGreatestCommonDivisor
    );
    this->extended->numerator.value.divideWithRemainder(
      denominatorGreatestCommonDivisor,
      this->extended->numerator.value,
      numeratorGreatestCommonDivisor
    );
  }
  this->shrinkExtendedPartIfPossible();
}

template < >
bool Polynomial<Rational>::isConstant(
  Rational* whichConstant
) const;

void Rational::operator=(const Polynomial<Rational>& other) {
  if (!other.isConstant(this)) {
    global.fatal
    << "Attemptto assign "
    << "non-constant polynomial to a Rational number is not allowed. "
    << global.fatal;
  }
}

bool Rational::isEqualTo(const Rational& b) const {
  if (this->extended == nullptr && b.extended == nullptr) {
    return (this->numeratorShort * b.denominatorShort ==
    b.numeratorShort * this->denominatorShort);
  }
  Rational crossProduct;
  crossProduct.assign(*this);
  crossProduct.subtract(b);
  return crossProduct.isEqualToZero();
}

bool Rational::isGreaterThanOrEqualTo(const Rational& right) const {
  if (this->extended == nullptr && right.extended == nullptr) {
    return (this->numeratorShort * right.denominatorShort >=
    right.numeratorShort * this->denominatorShort);
  }
  Rational crossProduct;
  crossProduct.assign(*this);
  crossProduct.subtract(right);
  return crossProduct.isPositiveOrZero();
}

std::string Rational::toMathML(
  const FormatExpressions* format,
  MathExpressionFormattingProperties* outputProperties
) const {
  (void) format;
  std::stringstream out;
  LargeInteger numerator = this->getNumerator();
  if (this->isInteger()) {
    return numerator.toMathML(format, outputProperties);
  }
  LargeIntegerUnsigned denominator = this->getDenominator();
  bool numeratorIsNegative = numerator.isNegative();
  bool canOmitMrow = format ==
  nullptr ? false : format->flagCanOmitHorizontalRowWrapper;
  if (numeratorIsNegative) {
    if (!canOmitMrow) {
      out << "<mrow>";
    }
    out << MathML::negativeSign;
    numerator.negate();
  }
  if (outputProperties != nullptr) {
    outputProperties->isOne = this->isEqualToOne();
    outputProperties->isNegativeOne = ((*this) == - 1);
    outputProperties->startsWithMinus = numeratorIsNegative;
    outputProperties->needsParenthesesForMultiplicationOnTheRight = false;
    outputProperties->needsParenthesesWhenLastAndMultipliedOnTheLeft =
    numeratorIsNegative;
  }
  out
  << "<mfrac>"
  << numerator.toMathML()
  << denominator.toMathML()
  << "</mfrac>";
  if (numeratorIsNegative && !canOmitMrow) {
    out << "</mrow>";
  }
  return out.str();
}

void Rational::computeFormattingProperties(
  const FormatExpressions* format,
  MathExpressionFormattingProperties* outputProperties
) const {
  (void) format;
  if (outputProperties == nullptr) {
    return;
  }
  outputProperties->needsParenthesesForMultiplicationOnTheRight = false;
  outputProperties->startsWithMinus = this->isNegative();
  outputProperties->needsParenthesesWhenLastAndMultipliedOnTheLeft =
  this->isNegative();
  outputProperties->isNegativeOne = this->isNegativeOne();
  outputProperties->startsWithDigit = !outputProperties->startsWithMinus;
}

std::string Rational::toString(const FormatExpressions* format) const {
  if (format != nullptr) {
    if (format->flagUseFrac) {
      return this->toStringFrac();
    }
  }
  std::stringstream out;
  if (this->extended == nullptr) {
    out << this->numeratorShort;
    if (this->denominatorShort != 1) {
      out << "/" << this->denominatorShort;
    }
  } else {
    std::string currentString;
    this->extended->numerator.toString(currentString);
    out << currentString;
    this->extended->denominator.toString(currentString);
    if (currentString != "1") {
      out << "/" << currentString;
    }
  }
  return out.str();
}

std::string Rational::toStringForFileOperations(FormatExpressions* notUsed)
const {
  (void) notUsed;
  // portable way of avoiding unused parameter warning
  std::stringstream out;
  if (this->extended == nullptr) {
    if (this->numeratorShort < 0) {
      out << "-";
    }
    int numeratorShortAbsoluteValue =
    this->numeratorShort < 0 ? - this->numeratorShort : this->numeratorShort;
    if (this->denominatorShort == 1) {
      out << numeratorShortAbsoluteValue;
    } else {
      out << numeratorShortAbsoluteValue << "_div_" << this->denominatorShort;
    }
    return out.str();
  }
  LargeInteger numeratorAbsoluteValue = this->extended->numerator;
  if (numeratorAbsoluteValue < 0) {
    out << "-";
    numeratorAbsoluteValue.sign = 1;
  }
  if (this->extended->denominator.isEqualToOne()) {
    out << numeratorAbsoluteValue.toString();
  } else {
    out
    << numeratorAbsoluteValue.toString()
    << "_div_"
    << this->extended->denominator.toString();
  }
  return out.str();
}

std::string Rational::toStringFrac() const {
  std::stringstream out;
  if (this->extended == nullptr) {
    if (this->numeratorShort < 0) {
      out << "-";
    }
    int numeratorShortAbsoluteValue =
    this->numeratorShort < 0 ? - this->numeratorShort : this->numeratorShort;
    if (this->denominatorShort == 1) {
      out << numeratorShortAbsoluteValue;
    } else {
      out
      << "\\frac{"
      << numeratorShortAbsoluteValue
      << "}{"
      << this->denominatorShort
      << "}";
    }
    return out.str();
  }
  LargeInteger numeratorAbsoluteValue = this->extended->numerator;
  if (numeratorAbsoluteValue < 0) {
    out << "-";
    numeratorAbsoluteValue.sign = 1;
  }
  if (this->extended->denominator.isEqualToOne()) {
    out << numeratorAbsoluteValue.toString();
  } else {
    out
    << "\\frac{"
    << numeratorAbsoluteValue.toString()
    << "}{"
    << this->extended->denominator.toString()
    << "}";
  }
  return out.str();
}

void Rational::operator=(const AlgebraicNumber& other) {
  bool isGood = other.isRational(this);
  if (!isGood) {
    global.fatal
    << "Attemptto assign the "
    << "non-rational algebraic number "
    << other.toString()
    << "to a rational number. "
    << global.fatal;
  }
}

Rational Rational::one() {
  return 1;
}

Rational Rational::zero() {
  return 0;
}

Rational Rational::zeroStatic() {
  return 0;
}

Rational Rational::oneStatic() {
  return 1;
}

bool Rational::assignStringFailureAllowed(const std::string& input) {
  this->makeZero();
  if (input == "") {
    return false;
  }
  if (input == "0") {
    return true;
  }
  int sign = 1;
  int readerDigit = - 1;
  bool hasDenominator = false;
  unsigned positionInString = 0;
  for (; positionInString < input.size(); positionInString ++) {
    if (input[positionInString] == '-') {
      sign = - 1;
      positionInString ++;
      break;
    }
    if (MathRoutines::isDigit(input[positionInString])) {
      break;
    }
    if (MathRoutines::isLatinLetter(input[positionInString])) {
      return false;
    }
  }
  std::string numeratorString;
  std::string denominatorString;
  for (; positionInString < input.size(); positionInString ++) {
    char currentDigit = input[positionInString];
    if (MathRoutines::isDigit(currentDigit, &readerDigit)) {
      numeratorString.push_back(currentDigit);
    } else if (input[positionInString] == '/') {
      positionInString ++;
      hasDenominator = true;
      break;
    } else {
      return false;
    }
  }
  for (; positionInString < input.size(); positionInString ++) {
    char currentDigit = input[positionInString];
    if (MathRoutines::isDigit(input[positionInString], &readerDigit)) {
      denominatorString.push_back(currentDigit);
    } else {
      return false;
    }
  }
  LargeIntegerUnsigned readerDenominator;
  if (hasDenominator) {
    readerDenominator.assignString(denominatorString);
    if (readerDenominator.isEqualToZero()) {
      return false;
    }
  }
  LargeIntegerUnsigned readerNumerator;
  readerNumerator.assignString(numeratorString);
  *this = readerNumerator;
  if (hasDenominator) {
    *this /= readerDenominator;
  }
  *this *= sign;
  return true;
}

void Rational::assignString(const std::string& input) {
  STACK_TRACE("Rational::assignString");
  if (!Rational::assignStringFailureAllowed(input)) {
    global.fatal
    << "Rational::assignString failed (likely a zero denominator). "
    << global.fatal;
  }
}

template < >
bool FormatExpressions::toStringIsFractionLikeWithUnitNumerator(
  const Rational& input,
  const FormatExpressions* format,
  int& outputSign,
  std::string& outputDenominatorString
) {
  if (input.isInteger()) {
    return false;
  }
  if (!input.getNumerator().value.isEqualToOne()) {
    return false;
  }
  outputSign = input.isNegative() ? - 1 : 1;
  outputDenominatorString = input.getDenominator().toString(format);
  return true;
}

template < >
bool FormatExpressions::toMathMLIsFractionLikeWithUnitNumerator(
  const Rational& input,
  const FormatExpressions* format,
  int& outputSign,
  std::string& outputDenominatorString
) {
  if (input.isInteger()) {
    return false;
  }
  if (!input.getNumerator().value.isEqualToOne()) {
    return false;
  }
  outputSign = input.isNegative() ? - 1 : 1;
  outputDenominatorString = input.getDenominator().toMathML(format);
  return true;
}

bool PolynomialComputationLimits::hasPolynomialAndMonomialLimits() const {
  return
  this->maximumMonomialOperations > 0 &&
  this->maximumPolynomialDivisions > 0;
}

std::string PolynomialComputationLimits::toString() const {
  std::stringstream out;
  out << "Monomial operation count: " << this->numberMonomialOperations;
  if (this->maximumMonomialOperations > 0) {
    out << ", with a limit of " << this->maximumMonomialOperations;
  }
  out << ". Polynomial divisions: " << this->numberPolynomialDivisions;
  if (this->maximumPolynomialDivisions > 0) {
    out << ", with a limit of " << this->maximumPolynomialDivisions;
  }
  out << ". Largest remainder RAM use: " << this->currentRAMRemainderMaximum;
  if (this->maximumRAMPerRemainder > 0) {
    out << ", with a limit of " << this->maximumRAMPerRemainder;
  }
  out << ".\n";
  return out.str();
}
