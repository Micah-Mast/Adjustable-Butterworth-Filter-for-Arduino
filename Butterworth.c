#include <Arduino.h>
#include <math.h>

#define PI 3.14159265358979323846
#define N 2
#define DT (1.0/2000.0)
#define W (2.0/DT)
#define GAMMA (PI / (2.0 * N))
#define DEBUG 0
#define TEST_SIGNAL 0

double a[N+1];
double cutoff_freq = 30.0; //starting point
double cutoff_freq_old = 30.0;
double wc;
double num[3];
double den[3];
double x[] = {0,0,0};
double y[] = {0,0,0};
int j = 0;

void find_a_coeffs(int k, int n) {
    double rfac = cos((k - 1) * GAMMA) / sin(k * GAMMA);
    a[k] = rfac * a[k - 1];

    if (k == n)
        return;

    find_a_coeffs(k + 1, n);
}

void find_discrete_coeffs(double K, double den_in[3]){
    // first we normalize to den[0] instead of K
    double normal = den_in[0];
    K /= normal;
    for (int i = 0; i < 3; i++) {
        den_in[i] /= normal;
    }
    #if DEBUG
    printf("\nDenominator after normalization:\n");
    for (int i = 0; i < 3; i++) {
        printf("%f, i=%d\n", den[i], i);
    }
    printf("\nK after normalization: %f\n", K);
    #endif

    //cutdown on amount of variables by taking advantage of the compiler
    //as much as we can, should have some speed increase maybe? Shouldn't be slower
    //since we're asking the cpu to keep everything out of ram if possible.
    #define D1 den_in[1]
    #define D2 den_in[2]

    #define num0  K
    #define num1  (2.0 * K)
    #define num2  K

    #define den0 (W*W + W*D1 + D2)
    #define den1 (-2*W*W + 2*D2)
    #define den2 (W*W - D1*W +D2)
    // normalize again so that den0 is 1
    #define n0  num0 / den0
    #define n1  num1 / den0
    #define n2  num2 / den0

    //should probably think of a better name
    #define d1  den1 / den0
    #define d2  den2 / den0

    num[0] = n0;
    num[1] = n1;
    num[2] = n2;
    den[0] = 1.0;
    den[1] = -d1;
    den[2] = -d2;
    return;
}

int read_pot() {
  int rawValue = analogRead(A0);
  int value = map(rawValue, 0, 1023, 1, 150); // map to cutoff frequencies; 
  return value;
}

void update_coeffs(){
    wc = 2.0 * PI * cutoff_freq;

    // Adjust cutoff
    double c[N+1];
    for (int i = 0; i <= N; i++) {
        c[N - i] = a[i] / pow(wc, i);
    }
    #if DEBUG
    // Print
    for (int i = 0; i <= N; i++) {
        printf("c[%d] = %f\n", i, c[i]);
    }
    #endif
    // Pass num and den where they become pointers which causes the original arrays to be modified
    find_discrete_coeffs(1.0, c);
}

// default implementation of map to long values was not good enough, I need floats
float map_float(float x, float in_min, float in_max, float out_min, float out_max)
{
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

void display_maths() {
  float t = micros() / 1.0e6;
  #if TEST_SIGNAL
    x[0] = sin(2*PI*2*t) + 0.5*sin(2*PI*25*t); //test input signal
  #else
    int temp = analogRead(A1);
    x[0] = map_float((float)temp, 250.0, 400.0, 0.0, 10.0);
  #endif
  y[0] = den[1]*y[1] + den[2]*y[2] + num[0]*x[0] + num[1]*x[1] + num[2]*x[2];

  if (j % 3 == 0) {
    Serial.print(2 * x[0]);
    Serial.print(" ");
    Serial.println(2 * y[0]);
  }

  delay(1); // Wait 1ms
  for (int i = 1; i >= 0; i--) {
    x[i+1] = x[i]; // store xi
    y[i+1] = y[i]; // store yi
  }

  ++j;
}

void setup() {
  // Initialize a before first cycle of coefficients()
  for (int i = 0; i <= N; i++) {
    a[i] = 0.0;
  }
  a[0] = 1.0;

  Serial.begin(115200);
  //since a is not based on cutoff_freq we can process this at startup
  find_a_coeffs(1, N);
}

void loop() {
  cutoff_freq_old = cutoff_freq;
  cutoff_freq = read_pot();
  if (cutoff_freq != cutoff_freq_old) update_coeffs();
  display_maths();
}
