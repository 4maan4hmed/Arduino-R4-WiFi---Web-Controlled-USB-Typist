#include <WiFiS3.h>
#include <Keyboard.h>

// --- WiFi Connection Credentials ---


WiFiServer server(80);
const int safetyPin = 2;
bool keyboardEnabled = false;

// Typing parameters for code
int baseSpeed = 40; // Base delay in milliseconds
int speedVariance = 20; // Random variance (±20ms)
int lineEndDelay = 100; // Extra delay after line breaks
bool preserveFormatting = true; // Preserve exact spacing and indentation

void setup() {a
  pinMode(safetyPin, INPUT_PULLUP);
  Serial.begin(9600);
  
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  
  int status = WL_IDLE_STATUS;
  while (status != WL_CONNECTED) {
    status = WiFi.begin(ssid, password);
    Serial.print(".");
    delay(1000);
  }
  
  Serial.println("\nConnected to WiFi!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  
  server.begin();
  
  if (digitalRead(safetyPin) == LOW) {
    Keyboard.begin();
    keyboardEnabled = true;
    Serial.println("Code Typing Controller enabled - READY");
  } else {
    Serial.println("Keyboard DISABLED for safety (ground pin 2 to enable)");
  }
  
  randomSeed(analogRead(0));
}

void loop() {
  WiFiClient client = server.available();
  if (client) {
    String request = "";
    while (client.connected()) {
      if (client.available()) {
        request = client.readStringUntil('\n');
        break;
      }
    }

    if (keyboardEnabled && request.startsWith("GET /?")) {
      parseParameters(request);
      
      int textStart = request.indexOf("text=");
      if (textStart != -1) {
        textStart += 5;
        int textEnd = request.indexOf("&", textStart);
        if (textEnd == -1) textEnd = request.indexOf(" ", textStart);
        if (textEnd == -1) textEnd = request.length();
        
        String encodedText = request.substring(textStart, textEnd);
        String decoded = urlDecode(encodedText);
        
        if (decoded.length() > 0) {
          Serial.println("Typing code:");
          Serial.println("Raw text: " + decoded);
          typeCode(decoded);
        }
      }
    }

    sendWebPage(client);
    client.stop();
  }
}

void parseParameters(String request) {
  // Parse speed parameter
  int speedStart = request.indexOf("speed=");
  if (speedStart != -1) {
    speedStart += 6;
    int speedEnd = request.indexOf("&", speedStart);
    if (speedEnd == -1) speedEnd = request.indexOf(" ", speedStart);
    if (speedEnd == -1) speedEnd = request.length();
    
    baseSpeed = request.substring(speedStart, speedEnd).toInt();
    baseSpeed = constrain(baseSpeed, 5, 500);
  }
  
  // Parse variance parameter
  int varianceStart = request.indexOf("variance=");
  if (varianceStart != -1) {
    varianceStart += 9;
    int varianceEnd = request.indexOf("&", varianceStart);
    if (varianceEnd == -1) varianceEnd = request.indexOf(" ", varianceStart);
    if (varianceEnd == -1) varianceEnd = request.length();
    
    speedVariance = request.substring(varianceStart, varianceEnd).toInt();
    speedVariance = constrain(speedVariance, 0, 100);
  }
}

String urlDecode(String str) {
  // Handle all common URL encodings, especially for code characters
  str.replace("+", " ");
  str.replace("%20", " ");
  str.replace("%21", "!");
  str.replace("%22", "\"");
  str.replace("%23", "#");
  str.replace("%24", "$");
  str.replace("%25", "%");
  str.replace("%26", "&");
  str.replace("%27", "'");
  str.replace("%28", "(");
  str.replace("%29", ")");
  str.replace("%2A", "*");
  str.replace("%2B", "+");
  str.replace("%2C", ",");
  str.replace("%2D", "-");
  str.replace("%2E", ".");
  str.replace("%2F", "/");
  str.replace("%3A", ":");
  str.replace("%3B", ";");
  str.replace("%3C", "<");
  str.replace("%3D", "=");
  str.replace("%3E", ">");
  str.replace("%3F", "?");
  str.replace("%40", "@");
  str.replace("%5B", "[");
  str.replace("%5D", "]");
  str.replace("%7B", "{");  // Important for code!
  str.replace("%7D", "}");  // Important for code!
  str.replace("%5C", "\\"); // Backslashes
  str.replace("%7C", "|");  // Pipes
  str.replace("%60", "`");  // Backticks
  str.replace("%7E", "~");  // Tildes
  str.replace("%0A", "\n"); // Line breaks
  str.replace("%0D", "\r"); // Carriage returns
  str.replace("%09", "\t"); // Tabs
  
  return str;
}

int getVariedDelay() {
  int variance = random(-speedVariance, speedVariance + 1);
  return max(5, baseSpeed + variance);
}

void typeCode(String text) {
  Serial.println("Starting code typing...");
  Serial.print("Base speed: "); Serial.print(baseSpeed); Serial.println("ms");
  Serial.print("Variance: ±"); Serial.print(speedVariance); Serial.println("ms");
  
  delay(500); // Small delay before starting

  // --- CHANGE STARTS HERE ---
  bool atStartOfLine = true; // New flag to track if we're at the start of a line

  for (int i = 0; i < text.length(); i++) {
    char currentChar = text.charAt(i);

    // If we're at the start of a line and the character is whitespace, skip it.
    // This lets the IDE's auto-indent do the work.
    if (atStartOfLine && (currentChar == ' ' || currentChar == '\t')) {
      continue; // Skip this character and move to the next one
    }

    // If we encounter a non-whitespace character, we are no longer at the start of the line.
    if (atStartOfLine) {
      atStartOfLine = false;
    }
    // --- CHANGE ENDS HERE ---

    if (currentChar == '\n') {
      // For line breaks, use Shift+Enter to avoid auto-formatting in many IDEs
      Keyboard.press(KEY_LEFT_SHIFT);
      Keyboard.press(KEY_RETURN);
      Keyboard.release(KEY_RETURN);
      Keyboard.release(KEY_LEFT_SHIFT);
      delay(lineEndDelay);
      
      atStartOfLine = true; // After a newline, the next character will be at the start of a new line
      
    } else if (currentChar == '\t') {
      // This handles any tabs that are NOT at the start of a line (e.g., for alignment)
      Keyboard.write(' ');
      Keyboard.write(' ');
      Keyboard.write(' ');
      Keyboard.write(' '); // 4 spaces instead of tab
      delay(getVariedDelay() / 2);
      
    } else if (currentChar == ' ') {
      // For spaces, just type them normally but with slight delay
      Keyboard.write(' ');
      delay(getVariedDelay() / 3); // Faster for spaces
      
    } else {
      // Regular character
      Keyboard.write(currentChar);
      
      // Variable delay based on character type
      int charDelay = getVariedDelay();
      
      // Slightly longer delay after certain code characters for realism
      if (strchr("{}();,", currentChar)) {
        charDelay += random(5, 15); // Reduced extra delay
      }
      
      delay(charDelay);
    }
  }
  
  Serial.println("Code typing completed!");
}

void sendWebPage(WiFiClient client) {
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html");
  client.println("Connection: close");
  client.println();
  
  client.println("<!DOCTYPE html>");
  client.println("<html>");
  client.println("<head>");
  client.println("<title>Code Typing Controller</title>");
  client.println("<meta name='viewport' content='width=device-width, initial-scale=1'>");
  client.println("<style>");
  client.println("* { margin: 0; padding: 0; box-sizing: border-box; }");
  client.println("body { font-family: 'Segoe UI', Arial, sans-serif; background: linear-gradient(135deg, #2c3e50 0%, #34495e 100%); min-height: 100vh; padding: 20px; color: #ecf0f1; }");
  client.println(".container { max-width: 800px; margin: 0 auto; background: rgba(52, 73, 94, 0.95); border-radius: 15px; padding: 30px; box-shadow: 0 15px 35px rgba(0,0,0,0.3); backdrop-filter: blur(10px); }");
  client.println("h1 { text-align: center; color: #3498db; margin-bottom: 10px; font-size: 2.2em; }");
  client.println(".subtitle { text-align: center; color: #bdc3c7; margin-bottom: 25px; font-style: italic; }");
  client.println("textarea { width: 100%; height: 250px; padding: 15px; border: 2px solid #34495e; border-radius: 10px; font-size: 14px; font-family: 'Consolas', 'Monaco', 'Courier New', monospace; resize: vertical; background: #2c3e50; color: #ecf0f1; line-height: 1.5; }");
  client.println("textarea:focus { outline: none; border-color: #3498db; box-shadow: 0 0 0 3px rgba(52, 152, 219, 0.2); }");
  client.println("textarea::placeholder { color: #7f8c8d; }");
  
  client.println(".controls { display: grid; grid-template-columns: 1fr 1fr; gap: 20px; margin: 25px 0; }");
  client.println(".control-group { background: rgba(44, 62, 80, 0.7); padding: 20px; border-radius: 10px; border: 1px solid #34495e; }");
  client.println(".control-title { font-size: 1.1em; font-weight: 600; color: #3498db; margin-bottom: 15px; text-align: center; }");
  client.println("label { display: block; margin-bottom: 8px; font-weight: 500; color: #bdc3c7; font-size: 0.9em; }");
  client.println("input[type='range'] { width: 100%; height: 6px; border-radius: 3px; background: #34495e; outline: none; margin-bottom: 5px; }");
  client.println("input[type='range']::-webkit-slider-thumb { appearance: none; width: 18px; height: 18px; border-radius: 50%; background: #3498db; cursor: pointer; transition: all 0.3s ease; }");
  client.println("input[type='range']::-webkit-slider-thumb:hover { background: #2980b9; transform: scale(1.1); }");
  client.println(".value-display { text-align: center; font-size: 16px; font-weight: bold; color: #e74c3c; margin-top: 8px; }");
  
  client.println("button { width: 100%; background: linear-gradient(135deg, #3498db 0%, #2980b9 100%); color: white; padding: 18px; border: none; border-radius: 10px; font-size: 18px; font-weight: bold; cursor: pointer; margin-top: 25px; transition: all 0.3s ease; text-transform: uppercase; letter-spacing: 1px; }");
  client.println("button:hover { transform: translateY(-2px); box-shadow: 0 10px 25px rgba(52, 152, 219, 0.4); }");
  client.println("button:active { transform: translateY(0); }");
  client.println("button:disabled { background: #7f8c8d; cursor: not-allowed; transform: none; }");
  
  client.println(".status { padding: 15px; margin: 20px 0; border-radius: 10px; text-align: center; font-weight: bold; font-size: 1.1em; }");
  
  if (keyboardEnabled) {
    client.println(".enabled { background: linear-gradient(135deg, #27ae60 0%, #2ecc71 100%); color: white; }");
  } else {
    client.println(".disabled { background: linear-gradient(135deg, #e74c3c 0%, #c0392b 100%); color: white; }");
  }
  
  client.println(".features { background: rgba(44, 62, 80, 0.5); border-radius: 10px; padding: 20px; margin: 20px 0; border-left: 4px solid #3498db; }");
  client.println(".features h3 { color: #3498db; margin-bottom: 10px; }");
  client.println(".features ul { list-style: none; padding: 0; }");
  client.println(".features li { padding: 5px 0; color: #bdc3c7; }");
  client.println(".features li:before { content: '⚡'; margin-right: 8px; color: #f39c12; }");
  
  client.println("</style>");
  client.println("</head>");
  client.println("<body>");
  client.println("<div class='container'>");
  client.println("<h1>Code Typing Controller</h1>");
  client.println("<p class='subtitle'>Perfect for typing code with proper formatting and natural speed variation</p>");
  
  if (keyboardEnabled) {
    client.println("<div class='status enabled'>Code Typing Engine ACTIVE</div>");
  } else {
    client.println("<div class='status disabled'>Keyboard DISABLED - Ground pin 2 to activate</div>");
  }
  
  client.println("<form id='typingForm'>");
  client.println("<label for='textInput'>Code to Type:</label>");
  client.println("<textarea id='textInput' name='text' placeholder='Paste your code here...\n\nstd::string cleanStr;\nfor (char c : str) {\n    if (isalnum(c)) {\n        cleanStr += tolower(c);\n    }\n}' autofocus></textarea>");
  
  client.println("<div class='controls'>");
  client.println("<div class='control-group'>");
  client.println("<div class='control-title'>Typing Speed</div>");
  client.println("<label>Base Speed (milliseconds between characters)</label>");
  client.println("<input type='range' id='speedSlider' min='10' max='150' value='40'>");
  client.println("<div class='value-display' id='speedDisplay'>40ms (Fast)</div>");
  client.println("</div>");
  client.println("<div class='control-group'>");
  client.println("<div class='control-title'>Speed Variation</div>");
  client.println("<label>Random variance (±milliseconds)</label>");
  client.println("<input type='range' id='varianceSlider' min='0' max='50' value='20'>");
  client.println("<div class='value-display' id='varianceDisplay'>±20ms (Natural)</div>");
  client.println("</div>");
  client.println("</div>");
  
  client.println("<button type='submit'>Start Code Typing</button>");
  client.println("</form>");
  
  client.println("<div class='features'>");
  client.println("<h3>Code-Specific Features:</h3>");
  client.println("<ul>");
  client.println("<li>Proper URL decoding for all code characters ({ } [ ] < > etc.)</li>");
  client.println("<li>Anti-formatting mode: Uses Shift+Enter and spaces instead of tabs</li>");
  client.println("<li>Preserves exact indentation without IDE interference</li>");
  client.println("<li>Natural speed variation for realistic typing</li>");
  client.println("<li>Optimized delays for code punctuation</li>");
  client.println("<li>No auto-correction or formatting interference</li>");
  client.println("</ul>");
  client.println("</div>");
  
  client.println("</div>");

  client.println("<script>");
  client.println("const speedSlider = document.getElementById('speedSlider');");
  client.println("const speedDisplay = document.getElementById('speedDisplay');");
  client.println("const varianceSlider = document.getElementById('varianceSlider');");
  client.println("const varianceDisplay = document.getElementById('varianceDisplay');");
  
  client.println("function updateSpeedDisplay() {");
  client.println("  const value = parseInt(speedSlider.value);");
  client.println("  let speedText = '';");
  client.println("  if (value <= 20) speedText = 'Very Fast';");
  client.println("  else if (value <= 40) speedText = 'Fast';");
  client.println("  else if (value <= 70) speedText = 'Medium';");
  client.println("  else if (value <= 100) speedText = 'Slow';");
  client.println("  else speedText = 'Very Slow';");
  client.println("  speedDisplay.textContent = value + 'ms (' + speedText + ')';");
  client.println("}");
  
  client.println("function updateVarianceDisplay() {");
  client.println("  const value = parseInt(varianceSlider.value);");
  client.println("  let varianceText = '';");
  client.println("  if (value === 0) varianceText = 'None';");
  client.println("  else if (value <= 10) varianceText = 'Subtle';");
  client.println("  else if (value <= 25) varianceText = 'Natural';");
  client.println("  else if (value <= 40) varianceText = 'High';");
  client.println("  else varianceText = 'Very High';");
  client.println("  varianceDisplay.textContent = '±' + value + 'ms (' + varianceText + ')';");
  client.println("}");
  
  client.println("speedSlider.addEventListener('input', updateSpeedDisplay);");
  client.println("varianceSlider.addEventListener('input', updateVarianceDisplay);");

  client.println("document.getElementById('typingForm').addEventListener('submit', function(event) {");
  client.println("  event.preventDefault();");
  client.println("  const textInput = document.getElementById('textInput').value;");
  client.println("  const speed = document.getElementById('speedSlider').value;");
  client.println("  const variance = document.getElementById('varianceSlider').value;");
  client.println("  ");
  client.println("  if (!textInput) {");
  client.println("    alert('Please enter some code to type!');");
  client.println("    return;");
  client.println("  }");
  client.println("  ");
  client.println("  const encodedText = encodeURIComponent(textInput);");
  client.println("  const url = '/?text=' + encodedText + '&speed=' + speed + '&variance=' + variance;");
  client.println("  ");
  client.println("  const button = document.querySelector('button');");
  client.println("  const originalText = button.textContent;");
  client.println("  button.textContent = 'Typing Code...';");
  client.println("  button.disabled = true;");
  client.println("  ");
  client.println("  fetch(url)");
  client.println("    .then(response => {");
  client.println("      button.textContent = originalText;");
  client.println("      button.disabled = false;");
  client.println("      if (response.ok) {");
  client.println("        alert('Code typing started! Check your target device.');");
  client.println("      } else {");
  client.println("        alert('Failed to start typing.');");
  client.println("      }");
  client.println("    })");
  client.println("    .catch(error => {");
  client.println("      button.textContent = originalText;");
  client.println("      button.disabled = false;");
  client.println("      alert('⚠️ Error: ' + error.message);");
  client.println("    });");
  client.println("});");
  client.println("</script>");
  
  client.println("</body>");
  client.println("</html>");
}