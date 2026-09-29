char receivedChar;
String buffer = "";

bool isValidNumber(const String& text)
{
    if (text.length() == 0) {
        return false;
    }

    bool hasDecimal = false;

    for (int i = 0; i < text.length(); i++) {
        char ch = text[i];

        if (isDigit(ch)) {
            continue;
        }
        else if (ch == '-' && i == 0) {
            continue;
        }
        else if (ch == '.') {
            if (hasDecimal) {
                return false;
            }

            hasDecimal = true;
        }
        else {
            return false;
        }
    }

    return true;
}

void setup() {
  Serial.begin(9600);
}

void loop() {
    if(Serial.available() > 0){
        receivedChar = Serial.read();

      if(receivedChar != '\n'){
        buffer += receivedChar;
      }

      else {
      int firstComma = buffer.indexOf(',');
      int secondComma = buffer.indexOf(',', firstComma + 1);

      if (firstComma < 0 || secondComma < 0) {
          // ERROR: unacceptable message
      }
      else {
          String messageType = buffer.substring(0, firstComma);
          String speedText = buffer.substring(firstComma + 1, secondComma);
          String steeringText = buffer.substring(secondComma + 1);

          if (messageType != "CMD") {
              // ERROR: wrong message type
          }
          else if (!isValidNumber(speedText) ||
                  !isValidNumber(steeringText)) {
              // ERROR: invalid numeric data
          }
          else {
              double speed = speedText.toFloat();
              double steeringAngle = steeringText.toFloat();

              if (speed < -1.0 || speed > 1.0 ||
                  steeringAngle < -25.0 || steeringAngle > 25.0) {
                  // ERROR: values out of range
              }
              else {
                  // Valid command.
                  // Actuator control comes later.
              }
          }
      }

      // Finished with this message, good or bad.
      buffer = "";
}

}
}
