#include <iostream>
#include <cmath>
#include <iomanip>
using namespace std;

// Function to display binary representation of a number
void printBinary(unsigned int value, int bits) {
    for (int i = bits - 1; i >= 0; i--) {
        cout << ((value >> i) & 1);
        if (i % 4 == 0 && i != 0) cout << " ";
    }
}

// Function to demonstrate floating-point number format
void demonstrateFloatFormat(float value) {
    unsigned int* ptr = reinterpret_cast<unsigned int*>(&value);
    unsigned int bits = *ptr;

    cout << "Number: " << value << endl;
    cout << "Binary representation: ";
    printBinary(bits, 32);
    cout << endl;

    // Extract components
    unsigned int sign = (bits >> 31) & 1;
    unsigned int exponent = (bits >> 23) & 0xFF;
    unsigned int mantissa = bits & 0x7FFFFF;

    cout << "Sign: " << sign << " (" << (sign ? "negative" : "positive") << ")" << endl;
    cout << "Exponent: " << exponent << " (biased), ";
    cout << "true: " << (int)(exponent - 127) << endl;
    cout << "Mantissa: ";
    printBinary(mantissa, 23);
    cout << endl << endl;
}

int main() {
    // Declare floating-point variables
    float a = 1.2f, b = 3.0f, c = 5.0f, sum = 0.0f;
    unsigned short ctrl, status;  // Variables for FPU control and status words

    cout << "=== Block 1: Summing three numbers using FPU ===" << endl;
    __asm {
        finit           // Initialize FPU
        fld a           // Load a into ST(0)
        fld b           // Load b into ST(0), a → ST(1)
        fadd            // ST(0) = a + b
        fld c           // Load c into ST(0), (a+b) → ST(1)
        fadd            // ST(0) = (a + b) + c
        fstp sum        // Store result in sum and pop from stack

        fstsw status    // Store status word
    }
    cout << "1. sum = " << sum << endl;
    cout << "Status word = " << hex << status << endl << endl;

    // Demonstrate format of number 16.02 (task 5)
    cout << "=== Demonstration of number 16.02 format ===" << endl;
    demonstrateFloatFormat(16.02f);

    cout << "=== Block 2: Creating NaN (Not a Number) ===" << endl;
    float nan_result = 0.0f;
    float zero = 0.0f;

    __asm {
        finit           // Initialize FPU
        fld zero        // Load zero into ST(0)
        fdiv zero       // 0/0 = NaN
        fstp nan_result // Store NaN result and pop

        fstsw status    // Store status word
    }

    cout << "2. NaN = " << nan_result;
    if (isnan(nan_result)) {
        cout << " (confirmed as NaN)" << endl;
    }
    cout << "Status word = " << hex << status << endl;

    // Show binary representation of NaN
    demonstrateFloatFormat(nan_result);

    cout << "=== Block 3: Division by zero demonstration ===" << endl;
    float div_result = 0.0f;
    float num = 1.1f;
    float denom = 0.0f;

    // First show division with masked exception (default)
    __asm {
        finit           // Initialize FPU
        fld num         // Load numerator into ST(0)
        fld denom       // Load denominator into ST(0), num → ST(1)
        fdiv            // 1.1 / 0 = infinity
        fstp div_result // Store result and pop
    }
    cout << "3a. With masked exception (default):" << endl;
    cout << "div_result = " << div_result;
    if (isinf(div_result)) {
        cout << " (infinity)";
    }
    cout << endl;

    // Now with unmasked exception
    div_result = 0.0f;
    __asm {
        finit           // Initialize FPU
        fstcw ctrl      // Store current control word
        mov ax, ctrl    // Load control word into AX register
        and ax, 0xFFFB  // Clear bit 2 (division by zero mask)
        mov ctrl, ax    // Store modified value back to ctrl
        fldcw ctrl      // Load modified control word into FPU

        fld num         // Load numerator into ST(0)
        fld denom       // Load denominator into ST(0), num → ST(1)
        fdiv            // Should trigger exception
        fstp div_result // This instruction might not execute

        fstsw status    // Store status word
        fstcw ctrl      // Store control word for verification
    }

    cout << "3b. With unmasked exception:" << endl;
    cout << "div_result = " << div_result << endl;
    cout << "Control word = " << hex << ctrl << endl;
    cout << "Status word = " << hex << status << endl;

    // Check status bits
    if (status & 0x04) { // Bit 2 - division by zero
        cout << "Exception detected: division by zero!" << endl;
    }

    cout << endl << "=== FPU registers analysis ===" << endl;
    cout << "In Turbo Debugger (TD) you can view:" << endl;
    cout << "- ST(0)-ST(7): FPU stack registers" << endl;
    cout << "- Status Word: operation status" << endl;
    cout << "- Control Word: control settings" << endl;
    cout << "- Tag Word: register states (empty/valid)" << endl;

    return 0;  // Program termination
}
