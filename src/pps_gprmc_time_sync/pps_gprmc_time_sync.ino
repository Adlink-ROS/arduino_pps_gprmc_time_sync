#include <SoftwareSerial.h>

const byte pps_in_pin = 2;
const byte pps_out_pin = 8;
const byte msg_pin = 9;
const byte rx_pin = 10;
const byte tx_pin = 11;
const bool inverse_logic = false;
SoftwareSerial gprmc_conn(rx_pin, tx_pin, inverse_logic);

const unsigned int trigger_freq = 1;
const unsigned long dt = 1000000 / trigger_freq; // => dt = 1 sec
const unsigned long dt_pps_pull_low = dt + 100000; // => dt + 100ms
const unsigned long dt_sent_gprmc = dt_pps_pull_low + 250000; // => dt_pps_pull_low + 250ms
unsigned long timestamp;
unsigned long trigger_start_time;
unsigned long ts_pps_high;
unsigned long ts_pps_low;
unsigned long ts_msg_high;
unsigned long ts_msg_low;
unsigned long i;

// PPS interrupt related variables
volatile unsigned long pps_interrupt_time = 0;
volatile bool pps_interrupt_flag = false;
volatile unsigned long pps_pulse_count = 0;

// Start timestamp: HH:MM:SS
int hh = 00;
int mm = 01;
int ss = 02;
// GPS coordinates from Taipei
char pos_latitude[] = "25.04776";
char pos_longitude[] = "121.53185";

// PPS interrupt service routine
void pps_interrupt_handler() {
  pps_interrupt_time = micros();
  pps_interrupt_flag = true;
  pps_pulse_count++;
}

void setup() {
  pinMode(rx_pin, INPUT);
  pinMode(tx_pin, OUTPUT);
  pinMode(pps_in_pin, INPUT); // PPS input
  pinMode(pps_out_pin, OUTPUT); // PPS output
  pinMode(msg_pin, OUTPUT); // Indicator of msg_sent
  
  Serial.begin(115200);
  gprmc_conn.begin(115200);
  
  // Attach interrupt to pps_in_pin (pin 2 = INT0 on Arduino Uno)
  attachInterrupt(digitalPinToInterrupt(pps_in_pin), pps_interrupt_handler, RISING);
  
  trigger_start_time = micros();
  
  Serial.println("PPS Interrupt Detection Initialized");
  Serial.print("Monitoring PPS input on pin: ");
  Serial.println(pps_in_pin);
}

void loop() {
  char buffer[128];
  byte CRC = 0;
  
  // Check if PPS interrupt occurred
  if (pps_interrupt_flag) {
    pps_interrupt_flag = false; // Clear the flag
    
    // Print PPS interrupt information
    Serial.print("PPS Interrupt detected at: ");
    Serial.print(pps_interrupt_time);
    Serial.print(" µs, Pulse count: ");
    Serial.println(pps_pulse_count);
    
    // Optional: Synchronize timing based on PPS input
    // You can reset or adjust your timing here if needed
    // trigger_start_time = pps_interrupt_time;
    // i = 0; // Reset counter if synchronizing
  }
  
  timestamp = micros() - trigger_start_time;
  if (timestamp >= dt*i + dt_sent_gprmc)
  {
    // digitalWrite(msg_pin, HIGH);
    // ts_msg_high = micros();
    
    i += 1;
    if (ss == 59)
    {
      ss = 0;
      if (mm == 59)
      {
        mm = 0;
        hh += 1;
      }
      else mm += 1;
    }
    else ss += 1;

    // Prepare GPRMC msg
    sprintf(buffer, "GPRMC,%02d%02d%02d,A,%s,N,%s,E,022.4,084.4,111125,,A", hh, mm, ss, pos_latitude, pos_longitude);
    for (byte x = 0; x < strlen(buffer); x++) {
      // XOR every character in between '$' and '*'
      CRC = CRC ^ buffer[x];
    }
    
    // Send GPRMC msg
    gprmc_conn.print("$");
    gprmc_conn.print(buffer);
    gprmc_conn.print("*");
    gprmc_conn.print(CRC, HEX);
    gprmc_conn.println();
  
    // digitalWrite(msg_pin, LOW);
    // ts_msg_low = micros();

#if 0 // Changed to 1 to enable debug messages
    // Print Debug Messages
    Serial.print("PPS out at: ");
    Serial.print(ts_pps_high);
    Serial.print("  PPS low after: ");
    Serial.print(ts_pps_low-ts_pps_high);
    Serial.print("  MSG high after: ");
    Serial.print(ts_msg_high-ts_pps_high);
    Serial.print("  MSG low after: ");
    Serial.print(ts_msg_low-ts_pps_high);
    Serial.print("  $");
    Serial.print(buffer);
    Serial.print("*");
    Serial.print(CRC, HEX);
    Serial.println();
#endif

  }
  else if (timestamp >= dt*i + dt_pps_pull_low)
  {
    // Pull pps to low
    digitalWrite(pps_out_pin, LOW);
    ts_pps_low = micros();
  }
  else if (timestamp >= dt*i)
  {
    // Pull pps to high
    digitalWrite(pps_out_pin, HIGH);  
    ts_pps_high = micros();
  }
}