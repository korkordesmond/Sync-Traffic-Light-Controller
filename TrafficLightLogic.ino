// Indicator that pedestrain can cross
const unsigned int CrossRequestLED = D4;

// West/East traffic lights
const unsigned int WE_GreenLED = D8;
const unsigned int WE_YellowLED = D7;
const unsigned int WE_RedLED = D6;

// North/South traffic lights
const unsigned int NS_GreenLED = D2;
const unsigned int NS_YellowLED = D1;
const unsigned int NS_RedLED = D0;

// Button for pedestrian to request for crossing
const unsigned int CrossRequestBtn = D5;

// Holds all defined states
enum TrafficState {
  STATE_NS_GREEN,
  STATE_NS_YELLOW,
  STATE_WE_GREEN,
  STATE_WE_YELLOW,
  STATE_CROSSING
};

// Initialize currentState and the last green state
TrafficState currentState = STATE_NS_GREEN;
TrafficState lastGreenDirection = STATE_NS_GREEN;

// Defines how long lights stay on
const unsigned long yellowDuration = 2000;
const unsigned long greenDuration = 5000;
const unsigned long crossDuration = 7000;
const unsigned long greenDurationShort = 3000;

const unsigned long debounceDuration = 50; 

unsigned long lastStateChangeTime = 0;
unsigned long lastDebounceTime = 0;
int lastButtonState = HIGH;
bool isCrossRequested = false;

void UpdateLight() {
  // turn all led off before updating lights
  digitalWrite(NS_GreenLED, LOW);
  digitalWrite(WE_GreenLED, LOW);
  digitalWrite(NS_YellowLED, LOW);
  digitalWrite(WE_YellowLED, LOW);
  digitalWrite(NS_RedLED, LOW);
  digitalWrite(WE_RedLED, LOW);
  digitalWrite(CrossRequestLED, LOW);
  
  switch(currentState) {
    case STATE_NS_GREEN:
      digitalWrite(NS_GreenLED, HIGH);
      digitalWrite(WE_RedLED, HIGH);
      break;
    case STATE_NS_YELLOW:
      digitalWrite(NS_YellowLED, HIGH);
      digitalWrite(WE_RedLED, HIGH);
      break;
    case STATE_WE_GREEN:
      digitalWrite(WE_GreenLED, HIGH);
      digitalWrite(NS_RedLED, HIGH);
      break;
    case STATE_WE_YELLOW:
      digitalWrite(WE_YellowLED, HIGH);
      digitalWrite(NS_RedLED, HIGH);
      break;
    case STATE_CROSSING:
      digitalWrite(CrossRequestLED, HIGH);
      digitalWrite(WE_RedLED, HIGH);
      digitalWrite(NS_RedLED, HIGH);
      break;
  }
}

// Returns nextState base on currentState or whether crossing is requested
TrafficState getNextState(TrafficState current, bool requested) {
  switch(current) {
    case STATE_NS_GREEN:
      lastGreenDirection = STATE_NS_GREEN;
      return requested ? STATE_CROSSING : STATE_NS_YELLOW;
    case STATE_NS_YELLOW:
      lastGreenDirection = STATE_WE_GREEN;
      return requested ? STATE_CROSSING : STATE_WE_GREEN;
    case STATE_WE_GREEN:
      lastGreenDirection = STATE_WE_GREEN;
      return requested ? STATE_CROSSING : STATE_WE_YELLOW;
    case STATE_WE_YELLOW:
      lastGreenDirection = STATE_NS_GREEN;
      return requested ? STATE_CROSSING : STATE_NS_GREEN;
    case STATE_CROSSING:
      return (lastGreenDirection == STATE_NS_GREEN) ? STATE_WE_GREEN : STATE_NS_GREEN;
    default:
      return STATE_NS_GREEN;
  }
}

void setup() {
  // Setting up pinModes
  pinMode(WE_GreenLED, OUTPUT);
  pinMode(NS_GreenLED, OUTPUT);
  pinMode(WE_YellowLED, OUTPUT);
  pinMode(NS_YellowLED, OUTPUT);
  pinMode(WE_RedLED, OUTPUT);
  pinMode(NS_RedLED, OUTPUT);
  pinMode(CrossRequestLED, OUTPUT);
  pinMode(CrossRequestBtn, INPUT_PULLUP);

  Serial.begin(9600); 
  Serial.println("Traffic Light FSM Online!");
  
  lastStateChangeTime = millis();
  UpdateLight();
}

void loop() {
  unsigned long currentTime = millis();

  // Debounce delay in other for it to settle
  if ((currentTime - lastDebounceTime) >= debounceDuration) {
    int reading = digitalRead(CrossRequestBtn);
    
    if (reading == LOW && lastButtonState == HIGH) {
      // ensures btn is pressed
      isCrossRequested = true;
      Serial.println(">> Pedestrian Request Detected!");
    }
    
    lastButtonState = reading;
    lastDebounceTime = currentTime;
  }

 // Setting Duration
  unsigned long currentDuration = greenDuration;
  
  if (currentState == STATE_CROSSING) {
    currentDuration = crossDuration;
  } else if (isCrossRequested && (currentState == STATE_NS_GREEN || currentState == STATE_WE_GREEN)) {
    currentDuration = greenDurationShort;
  } else if (currentState == STATE_NS_YELLOW || currentState == STATE_WE_YELLOW) {
    currentDuration = yellowDuration;
  }


  // Checks if duration is up
  if ((currentTime - lastStateChangeTime) >= currentDuration) {
    TrafficState nextState = getNextState(currentState, isCrossRequested);
    
    currentState = nextState;
    lastStateChangeTime = currentTime;
    
    Serial.print("State Change: ");
    Serial.println(currentState);// prints the index of the state in TrafficState
    
    UpdateLight();
    isCrossRequested = false; // resets isCrossRequested
  }
}
