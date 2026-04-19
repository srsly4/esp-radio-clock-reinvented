

#define SEC_A 0
#define SEC_B 1
#define SEC_C 2
#define SEC_D 3
#define SEC_E 4
#define SEC_F 5
#define SEC_G 6

#define DIGIT_1 0
#define DIGIT_2 1
#define DIGIT_3 2
#define DIGIT_4 3

#define PORT_CATHODE_G1 11
#define PORT_CATHODE_G2 12

#define PORT_LCD_5 2
#define PORT_LCD_6 3
#define PORT_LCD_7 4
#define PORT_LCD_8 5
#define PORT_LCD_9 6
#define PORT_LCD_10 7
#define PORT_LCD_12 8
#define PORT_LCD_13 9
#define PORT_LCD_15 A0
#define PORT_LCD_16 A1
#define PORT_LCD_17 A2
#define PORT_LCD_18 A3
#define PORT_LCD_19 A4
#define PORT_LCD_20 A5
#define PORT_LCD_21 10
#define PORT_LCD_30 13

#define PORT_SEPARATOR PORT_LCD_30

void setup() {
  pinMode(PORT_CATHODE_G1, OUTPUT);
  pinMode(PORT_CATHODE_G2, OUTPUT);
  digitalWrite(PORT_CATHODE_G1, LOW);
  digitalWrite(PORT_CATHODE_G2, LOW);
  
  pinMode(PORT_LCD_5, OUTPUT);
  pinMode(PORT_LCD_6, OUTPUT);
  pinMode(PORT_LCD_7, OUTPUT);
  pinMode(PORT_LCD_8, OUTPUT);
  pinMode(PORT_LCD_9, OUTPUT);
  pinMode(PORT_LCD_10, OUTPUT);
  pinMode(PORT_LCD_12, OUTPUT);
  pinMode(PORT_LCD_13, OUTPUT);
  pinMode(PORT_LCD_15, OUTPUT);
  pinMode(PORT_LCD_16, OUTPUT);
  pinMode(PORT_LCD_17, OUTPUT);
  pinMode(PORT_LCD_18, OUTPUT);
  pinMode(PORT_LCD_19, OUTPUT);
  pinMode(PORT_LCD_20, OUTPUT);
  pinMode(PORT_LCD_21, OUTPUT);
  pinMode(PORT_LCD_30, OUTPUT);

  Serial.begin(9600);
}

uint8_t digit1_state = 0b00000000;
uint8_t digit2_state = 0b00000000;
uint8_t digit3_state = 0b00000000;
uint8_t digit4_state = 0b00000000;
uint8_t separator_state = 0x00;

uint8_t get_cathode_port(uint8_t section, uint8_t digit) {
  switch (digit) {
    case DIGIT_1:
      switch (section) {
        case SEC_A:
        case SEC_D:
          return PORT_CATHODE_G1;
        case SEC_B:
        case SEC_G:
        case SEC_E:
        case SEC_C:
          return PORT_CATHODE_G2;
        break;
        default:
          return PORT_CATHODE_G1;
      }
    break;
    case DIGIT_2:
    case DIGIT_4:
      switch (section) {
        case SEC_G:
        case SEC_E:
        case SEC_D:
        case SEC_F:
          return PORT_CATHODE_G1;
        case SEC_A:
        case SEC_B:
        case SEC_C:
          return PORT_CATHODE_G2;
        break;
        default:
          return PORT_CATHODE_G1;
      }
    break;
    case DIGIT_3:
      switch (section) {
        case SEC_A:
        case SEC_B:
        case SEC_C:
          return PORT_CATHODE_G1;
        case SEC_G:
        case SEC_E:
        case SEC_D:
        case SEC_F:
          return PORT_CATHODE_G2;
        break;
        default:
          return PORT_CATHODE_G1;
      }
    break;
    default:
    return PORT_CATHODE_G1;
  }
}

uint8_t get_anode_port(uint8_t section, uint8_t digit) {
   switch (digit) {
      case DIGIT_1:
      switch (section) {
        case SEC_A:
          return PORT_LCD_7;
        case SEC_B:
          return PORT_LCD_6;
        case SEC_C:
          return PORT_LCD_9;
        case SEC_D:
          return PORT_LCD_8;
        case SEC_E:
          return PORT_LCD_8;
        case SEC_F:
          return PORT_LCD_5;
        case SEC_G:
          return PORT_LCD_7;
        default:
        return PORT_LCD_5;
      }
      break;
      case DIGIT_2:
      switch (section) {
        case SEC_A:
          return PORT_LCD_13;
        case SEC_B:
          return PORT_LCD_10;
        case SEC_C:
          return PORT_LCD_12;
        case SEC_D:
          return PORT_LCD_12;
        case SEC_E:
          return PORT_LCD_9;
        case SEC_F:
          return PORT_LCD_13;
        case SEC_G:
          return PORT_LCD_10;
        default:
        return PORT_LCD_5;
      }

      break;
      case DIGIT_3:
      switch (section) {
        case SEC_A:
          return PORT_LCD_15;
        case SEC_B:
          return PORT_LCD_16;
        case SEC_C:
          return PORT_LCD_17;
        case SEC_D:
          return PORT_LCD_17;
        case SEC_E:
          return PORT_LCD_18;
        case SEC_F:
          return PORT_LCD_15;
        case SEC_G:
          return PORT_LCD_16;
        default:
        return PORT_LCD_5;
      }

      break;
      case DIGIT_4:
      switch (section) {
        case SEC_A:
          return PORT_LCD_21;
        case SEC_B:
          return PORT_LCD_19;
        case SEC_C:
          return PORT_LCD_20;
        case SEC_D:
          return PORT_LCD_20;
        case SEC_E:
          return PORT_LCD_18;
        case SEC_F:
          return PORT_LCD_21;
        case SEC_G:
          return PORT_LCD_19;
        default:
        return PORT_LCD_5;
      }

      break;
      default:
      return PORT_LCD_5;
   }
}

void display_digit_state(uint8_t cathode_port, uint8_t digit, uint8_t digit_state) {
  uint8_t section = SEC_A;
  while (section <= SEC_G) {
    uint8_t target_cathode_port = get_cathode_port(section, digit);
    if (target_cathode_port == cathode_port) {
      uint8_t anode_port = get_anode_port(section, digit);
      digitalWrite(anode_port, digit_state & 0x01 ? HIGH : LOW);
    }
    digit_state = digit_state >> 1;
    section = section + 1;
  }  
}

void display_state(uint8_t cathode_port) {
  digitalWrite(PORT_LCD_5, LOW);
  digitalWrite(PORT_LCD_6, LOW);
  digitalWrite(PORT_LCD_7, LOW);
  digitalWrite(PORT_LCD_8, LOW);
  digitalWrite(PORT_LCD_9, LOW);
  digitalWrite(PORT_LCD_10, LOW);
  digitalWrite(PORT_LCD_12, LOW);
  digitalWrite(PORT_LCD_13, LOW);
  digitalWrite(PORT_LCD_15, LOW);
  digitalWrite(PORT_LCD_16, LOW);
  digitalWrite(PORT_LCD_17, LOW);
  digitalWrite(PORT_LCD_18, LOW);
  digitalWrite(PORT_LCD_19, LOW);
  digitalWrite(PORT_LCD_20, LOW);
  digitalWrite(PORT_LCD_21, LOW);
  digitalWrite(PORT_LCD_30, LOW);
  
  digitalWrite(cathode_port, HIGH);
  display_digit_state(cathode_port, DIGIT_1, digit1_state);
  display_digit_state(cathode_port, DIGIT_2, digit2_state);
  display_digit_state(cathode_port, DIGIT_3, digit3_state);
  display_digit_state(cathode_port, DIGIT_4, digit4_state);
  if (cathode_port == PORT_CATHODE_G1 && separator_state > 0) {
    // display separator if enabled
    digitalWrite(PORT_SEPARATOR, HIGH);
  }

  
  delay(10);
  digitalWrite(cathode_port, LOW);
}

uint8_t command_byte = 0;

void execute_command(uint8_t command, uint8_t argument) {
  switch (command) {
    case 0x01: // set digit 1
      digit1_state = argument;
    break;
    case 0x02: // set digit 2
      digit2_state = argument;
    break;
    case 0x03: // set digit 3
      digit3_state = argument;
    break;
    case 0x04: // set digit 4
      digit4_state = argument;
    break;
    case 0x10: // set separator on/off
      separator_state = argument;
    break;
    default:
    break;
  }
}

void check_serial_commands() {
  char s [10];
  if (Serial.available() > 0) {
    uint8_t received = Serial.read();

    if (command_byte > 0) {
      uint8_t argument = received;
      execute_command(command_byte, argument);
      command_byte = 0;
    } else {
      command_byte = received;
    }
  }
}

// the loop function runs over and over again forever
void loop() {
  check_serial_commands();
  display_state(PORT_CATHODE_G1);

  check_serial_commands();
  display_state(PORT_CATHODE_G2);
// test pattern for all digits
//  for (uint8_t digit = DIGIT_1; digit <= DIGIT_4; digit++) {
//    for (uint8_t section = SEC_A; section <= SEC_G; section++) {
//      uint8_t cathode_port = get_cathode_port(section, digit);
//      uint8_t anode_port = get_anode_port(section, digit);
//
//      digitalWrite(cathode_port, HIGH);
//      digitalWrite(anode_port, HIGH);
//
//      delay(500);
//      
//      digitalWrite(cathode_port, LOW);
//      digitalWrite(anode_port, LOW);
//    }
//  }
}
