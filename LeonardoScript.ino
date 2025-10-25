#include <Keyboard.h>
#include <Mouse.h>
#include <EEPROM.h>

// ============================================
// LEONARDSCRIPT - Enhanced Scripting Language
// ============================================

#define SLOT_COUNT 3
#define SLOT_SIZE 300
#define MAX_VARS 20
#define MAX_LINES 100

// Variable structure
struct Variable
{
  String name;
  int value;
};

Variable vars[MAX_VARS];
int varCount = 0;

// Script storage
String ramScripts[SLOT_COUNT];
int currentLine = 0;

// Execution context
struct ExecContext
{
  bool skipMode;
  int skipUntil; // 0=none, 1=endif, 2=endfor, 3=endwhile
};

ExecContext ctx = {false, 0};

void setup()
{
  Serial.begin(9600);
  while (!Serial)
  {
    ; // Wait for serial port to connect
  }

  Keyboard.begin();
  Mouse.begin();

  Serial.println(F("╔═══════════════════════════════════════╗"));
  Serial.println(F("║     LEONARDSCRIPT v2.0 READY         ║"));
  Serial.println(F("╚═══════════════════════════════════════╝"));
  Serial.println(F("Type 'help' for commands"));
  Serial.println();
}

void loop()
{
  if (Serial.available())
  {
    String input = Serial.readStringUntil('\n');
    input.trim();
    if (input.length() > 0)
    {
      handleCommand(input);
    }
  }
}

// ============================================
// COMMAND HANDLER
// ============================================

void handleCommand(String cmd)
{
  cmd.toLowerCase();

  // Script loading
  if (cmd.startsWith("load "))
  {
    int slot = cmd.substring(5).toInt();
    if (slot >= SLOT_COUNT || slot < 0)
    {
      Serial.println(F("Error: Invalid slot number"));
      return;
    }
    loadScript(slot);
  }

  // Script execution
  else if (cmd.startsWith("run "))
  {
    int slot = cmd.substring(4).toInt();
    if (slot >= SLOT_COUNT || slot < 0)
    {
      Serial.println(F("Error: Invalid slot number"));
      return;
    }
    Serial.println(F("Executing script..."));
    runScript(ramScripts[slot]);
    Serial.println(F("Done."));
  }

  // Store to EEPROM
  else if (cmd.startsWith("store "))
  {
    int slot = cmd.substring(6).toInt();
    if (slot >= SLOT_COUNT || slot < 0)
    {
      Serial.println(F("Error: Invalid slot number"));
      return;
    }
    storeToEEPROM(slot);
  }

  // Restore from EEPROM
  else if (cmd.startsWith("restore "))
  {
    int slot = cmd.substring(8).toInt();
    if (slot >= SLOT_COUNT || slot < 0)
    {
      Serial.println(F("Error: Invalid slot number"));
      return;
    }
    restoreFromEEPROM(slot);
  }

  // View script
  else if (cmd.startsWith("view "))
  {
    int slot = cmd.substring(5).toInt();
    if (slot >= SLOT_COUNT || slot < 0)
    {
      Serial.println(F("Error: Invalid slot number"));
      return;
    }
    viewScript(slot);
  }

  // Clear script
  else if (cmd.startsWith("clear "))
  {
    int slot = cmd.substring(6).toInt();
    if (slot >= SLOT_COUNT || slot < 0)
    {
      Serial.println(F("Error: Invalid slot number"));
      return;
    }
    ramScripts[slot] = "";
    Serial.println(F("Script cleared."));
  }

  // List commands
  else if (cmd == "list ram")
  {
    listRAM();
  }
  else if (cmd == "list eeprom")
  {
    listEEPROM();
  }
  else if (cmd == "list vars")
  {
    listVariables();
  }

  // Documentation
  else if (cmd == "syntax")
  {
    showSyntax();
  }
  else if (cmd == "examples")
  {
    showExamples();
  }
  else if (cmd == "help")
  {
    showHelp();
  }

  // System info
  else if (cmd == "info")
  {
    showSystemInfo();
  }

  else
  {
    Serial.println(F("Unknown command. Type 'help'"));
  }
}

// ============================================
// SCRIPT LOADING
// ============================================

void loadScript(int slot)
{
  ramScripts[slot] = "";
  Serial.println(F("Enter script (type 'EOF' on new line to finish):"));
  Serial.println(F("---"));

  while (true)
  {
    while (!Serial.available())
      ;
    String line = Serial.readStringUntil('\n');
    line.trim();

    if (line.equalsIgnoreCase("EOF"))
    {
      break;
    }

    ramScripts[slot] += line + "\n";
  }

  Serial.println(F("---"));
  Serial.print(F("Loaded "));
  Serial.print(ramScripts[slot].length());
  Serial.print(F(" chars to slot "));
  Serial.println(slot);
}

// ============================================
// EEPROM OPERATIONS
// ============================================

void storeToEEPROM(int slot)
{
  String script = ramScripts[slot];

  for (int i = 0; i < SLOT_SIZE; i++)
  {
    char c = (i < script.length()) ? script[i] : '\0';
    EEPROM.write(slot * SLOT_SIZE + i, c);
  }

  Serial.print(F("Stored slot "));
  Serial.print(slot);
  Serial.println(F(" to EEPROM"));
}

void restoreFromEEPROM(int slot)
{
  ramScripts[slot] = "";

  for (int i = 0; i < SLOT_SIZE; i++)
  {
    char c = EEPROM.read(slot * SLOT_SIZE + i);
    if (c == '\0')
      break;
    ramScripts[slot] += c;
  }

  Serial.print(F("Restored slot "));
  Serial.print(slot);
  Serial.print(F(" ("));
  Serial.print(ramScripts[slot].length());
  Serial.println(F(" chars)"));
}

// ============================================
// SCRIPT EXECUTION ENGINE
// ============================================

void runScript(String script)
{
  // Reset execution context
  varCount = 0;
  ctx.skipMode = false;
  ctx.skipUntil = 0;

  // Parse into lines
  String lines[MAX_LINES];
  int lineCount = splitLines(script, lines, MAX_LINES);

  // Execute
  executeLines(lines, lineCount, 0, lineCount - 1);
}

int splitLines(String script, String *lines, int maxLines)
{
  int count = 0;

  while (script.length() > 0 && count < maxLines)
  {
    int idx = script.indexOf('\n');

    if (idx == -1)
    {
      lines[count++] = script;
      break;
    }
    else
    {
      lines[count++] = script.substring(0, idx);
      script = script.substring(idx + 1);
    }
  }

  return count;
}

void executeLines(String *lines, int count, int start, int end)
{
  for (int i = start; i <= end; i++)
  {
    String line = lines[i];
    line.trim();

    // Skip empty lines and comments
    if (line.length() == 0 || line.startsWith("//") || line.startsWith("#"))
    {
      continue;
    }

    executeLine(line, lines, count, i);
  }
}

void executeLine(String line, String *lines, int count, int &index)
{
  line.toLowerCase();

  // Variable assignment: let x = 10
  if (line.startsWith("let "))
  {
    parseLet(line);
  }

  // Variable increment: inc x
  else if (line.startsWith("inc "))
  {
    String varName = line.substring(4);
    varName.trim();
    int val = getVar(varName);
    setVar(varName, val + 1);
  }

  // Variable decrement: dec x
  else if (line.startsWith("dec "))
  {
    String varName = line.substring(4);
    varName.trim();
    int val = getVar(varName);
    setVar(varName, val - 1);
  }

  // Conditional: if x > 5
  else if (line.startsWith("if "))
  {
    String condition = line.substring(3);

    if (!evalCondition(condition))
    {
      // Skip to endif
      int depth = 1;
      while (index < count && depth > 0)
      {
        index++;
        String nextLine = lines[index];
        nextLine.trim();
        nextLine.toLowerCase();

        if (nextLine.startsWith("if "))
          depth++;
        else if (nextLine.startsWith("endif"))
          depth--;
      }
    }
  }

  // Loop: for i = 0 to 10
  else if (line.startsWith("for "))
  {
    executeForLoop(line, lines, count, index);
  }

  // While loop: while x < 10
  else if (line.startsWith("while "))
  {
    executeWhileLoop(line, lines, count, index);
  }

  // Print to serial
  else if (line.startsWith("print "))
  {
    String msg = line.substring(6);
    msg.trim();

    // Check if it's a variable
    if (msg.length() > 0 && !msg.startsWith("\""))
    {
      Serial.println(getVar(msg));
    }
    else
    {
      // Remove quotes if present
      if (msg.startsWith("\"") && msg.endsWith("\""))
      {
        msg = msg.substring(1, msg.length() - 1);
      }
      Serial.println(msg);
    }
  }

  // Keyboard commands
  else if (line.startsWith("type "))
  {
    String text = line.substring(5);
    text.trim();
    if (text.startsWith("\"") && text.endsWith("\""))
    {
      text = text.substring(1, text.length() - 1);
    }
    Keyboard.print(text);
  }

  else if (line.startsWith("key "))
  {
    executeKeyPress(line.substring(4));
  }

  else if (line.startsWith("hotkey "))
  {
    executeHotkey(line.substring(7));
  }

  // Mouse commands
  else if (line.startsWith("mouse move "))
  {
    executeMouseMove(line.substring(11));
  }

  else if (line.startsWith("mouse click"))
  {
    if (line.indexOf("right") != -1)
    {
      Mouse.click(MOUSE_RIGHT);
    }
    else if (line.indexOf("middle") != -1)
    {
      Mouse.click(MOUSE_MIDDLE);
    }
    else
    {
      Mouse.click(MOUSE_LEFT);
    }
  }

  // Delay
  else if (line.startsWith("wait "))
  {
    int ms = line.substring(5).toInt();
    delay(ms);
  }

  // Ignore endif, endfor, endwhile
  else if (line.startsWith("end"))
  {
    // Do nothing
  }

  else
  {
    Serial.print(F("Unknown command: "));
    Serial.println(line);
  }
}

// ============================================
// CONTROL STRUCTURES
// ============================================

void executeForLoop(String line, String *lines, int count, int &index)
{
  // Parse: for i = 0 to 10
  String params = line.substring(4);
  int eqPos = params.indexOf('=');
  int toPos = params.indexOf("to");

  if (eqPos == -1 || toPos == -1)
  {
    Serial.println(F("Error: Invalid for syntax"));
    return;
  }

  String varName = params.substring(0, eqPos);
  varName.trim();

  int startVal = params.substring(eqPos + 1, toPos).toInt();
  int endVal = params.substring(toPos + 2).toInt();

  // Find endfor
  int loopStart = index;
  int loopEnd = findBlockEnd(lines, count, index, "for", "endfor");

  if (loopEnd == -1)
  {
    Serial.println(F("Error: Missing endfor"));
    return;
  }

  // Execute loop
  for (int i = startVal; i <= endVal; i++)
  {
    setVar(varName, i);
    executeLines(lines, count, loopStart + 1, loopEnd - 1);
  }

  index = loopEnd;
}

void executeWhileLoop(String line, String *lines, int count, int &index)
{
  // Parse: while x < 10
  String condition = line.substring(6);

  int loopStart = index;
  int loopEnd = findBlockEnd(lines, count, index, "while", "endwhile");

  if (loopEnd == -1)
  {
    Serial.println(F("Error: Missing endwhile"));
    return;
  }

  // Execute loop
  int iterations = 0;
  while (evalCondition(condition) && iterations < 1000)
  {
    executeLines(lines, count, loopStart + 1, loopEnd - 1);
    iterations++;
  }

  if (iterations >= 1000)
  {
    Serial.println(F("Warning: Loop limit reached"));
  }

  index = loopEnd;
}

int findBlockEnd(String *lines, int count, int start, String startKeyword, String endKeyword)
{
  int depth = 1;

  for (int i = start + 1; i < count; i++)
  {
    String line = lines[i];
    line.trim();
    line.toLowerCase();

    if (line.startsWith(startKeyword + " "))
      depth++;
    else if (line.startsWith(endKeyword))
    {
      depth--;
      if (depth == 0)
        return i;
    }
  }

  return -1;
}

// ============================================
// EXPRESSION EVALUATION
// ============================================

bool evalCondition(String cond)
{
  cond.trim();

  // Find operator
  int opPos = -1;
  String op = "";

  if ((opPos = cond.indexOf(">=")) != -1)
    op = ">=";
  else if ((opPos = cond.indexOf("<=")) != -1)
    op = "<=";
  else if ((opPos = cond.indexOf("!=")) != -1)
    op = "!=";
  else if ((opPos = cond.indexOf("==")) != -1)
    op = "==";
  else if ((opPos = cond.indexOf('>')) != -1)
    op = ">";
  else if ((opPos = cond.indexOf('<')) != -1)
    op = "<";
  else if ((opPos = cond.indexOf('=')) != -1)
    op = "=";

  if (opPos == -1)
    return false;

  String left = cond.substring(0, opPos);
  String right = cond.substring(opPos + op.length());
  left.trim();
  right.trim();

  int lval = getVar(left);
  int rval = getVar(right);

  if (op == ">" || op == ">")
    return lval > rval;
  if (op == "<")
    return lval < rval;
  if (op == ">=")
    return lval >= rval;
  if (op == "<=")
    return lval <= rval;
  if (op == "==" || op == "=")
    return lval == rval;
  if (op == "!=")
    return lval != rval;

  return false;
}

// ============================================
// VARIABLE MANAGEMENT
// ============================================

void parseLet(String line)
{
  int eqPos = line.indexOf('=');
  if (eqPos == -1)
    return;

  String name = line.substring(4, eqPos);
  String valueStr = line.substring(eqPos + 1);
  name.trim();
  valueStr.trim();

  int value = getVar(valueStr);
  setVar(name, value);
}

void setVar(String name, int value)
{
  name.trim();

  for (int i = 0; i < varCount; i++)
  {
    if (vars[i].name.equalsIgnoreCase(name))
    {
      vars[i].value = value;
      return;
    }
  }

  if (varCount < MAX_VARS)
  {
    vars[varCount].name = name;
    vars[varCount].value = value;
    varCount++;
  }
}

int getVar(String name)
{
  name.trim();

  // Check if it's a number
  if (name.length() > 0 && (isdigit(name[0]) || name[0] == '-'))
  {
    return name.toInt();
  }

  // Look up variable
  for (int i = 0; i < varCount; i++)
  {
    if (vars[i].name.equalsIgnoreCase(name))
    {
      return vars[i].value;
    }
  }

  return 0; // Default value
}

// ============================================
// INPUT/OUTPUT COMMANDS
// ============================================

void executeKeyPress(String keyStr)
{
  keyStr.trim();
  keyStr.toUpperCase();

  if (keyStr == "ENTER")
    Keyboard.write(KEY_RETURN);
  else if (keyStr == "ESC")
    Keyboard.write(KEY_ESC);
  else if (keyStr == "TAB")
    Keyboard.write(KEY_TAB);
  else if (keyStr == "BACKSPACE")
    Keyboard.write(KEY_BACKSPACE);
  else if (keyStr == "DELETE")
    Keyboard.write(KEY_DELETE);
  else if (keyStr == "UP")
    Keyboard.write(KEY_UP_ARROW);
  else if (keyStr == "DOWN")
    Keyboard.write(KEY_DOWN_ARROW);
  else if (keyStr == "LEFT")
    Keyboard.write(KEY_LEFT_ARROW);
  else if (keyStr == "RIGHT")
    Keyboard.write(KEY_RIGHT_ARROW);
  else if (keyStr.length() == 1)
    Keyboard.write(keyStr[0]);
}

void executeHotkey(String keys)
{
  keys.trim();
  keys.toUpperCase();

  // Parse modifiers
  bool ctrl = (keys.indexOf("CTRL") != -1);
  bool alt = (keys.indexOf("ALT") != -1);
  bool shift = (keys.indexOf("SHIFT") != -1);
  bool win = (keys.indexOf("WIN") != -1);

  // Press modifiers
  if (ctrl)
    Keyboard.press(KEY_LEFT_CTRL);
  if (alt)
    Keyboard.press(KEY_LEFT_ALT);
  if (shift)
    Keyboard.press(KEY_LEFT_SHIFT);
  if (win)
    Keyboard.press(KEY_LEFT_GUI);

  // Press main key
  if (keys.indexOf("DEL") != -1)
    Keyboard.press(KEY_DELETE);
  else if (keys.indexOf("ESC") != -1)
    Keyboard.press(KEY_ESC);
  else
  {
    // Find last character (the actual key)
    int lastSpace = keys.lastIndexOf(' ');
    if (lastSpace != -1 && lastSpace < keys.length() - 1)
    {
      char key = keys[lastSpace + 1];
      Keyboard.press(key);
    }
  }

  delay(100);
  Keyboard.releaseAll();
}

void executeMouseMove(String params)
{
  params.trim();

  int spacePos = params.indexOf(' ');
  if (spacePos == -1)
    return;

  int dx = params.substring(0, spacePos).toInt();
  int dy = params.substring(spacePos + 1).toInt();

  Mouse.move(dx, dy, 0);
}

// ============================================
// INFORMATION DISPLAY
// ============================================

void listRAM()
{
  Serial.println(F("╔═══ RAM SLOTS ═══╗"));
  for (int i = 0; i < SLOT_COUNT; i++)
  {
    Serial.print(F("║ Slot "));
    Serial.print(i);
    Serial.print(F(": "));

    if (ramScripts[i].length() > 0)
    {
      Serial.print(ramScripts[i].length());
      Serial.println(F(" chars"));
    }
    else
    {
      Serial.println(F("empty"));
    }
  }
  Serial.println(F("╚═════════════════╝"));
}

void listEEPROM()
{
  Serial.println(F("╔═══ EEPROM SLOTS ═══╗"));
  for (int i = 0; i < SLOT_COUNT; i++)
  {
    Serial.print(F("║ Slot "));
    Serial.print(i);
    Serial.print(F(": "));

    char c = EEPROM.read(i * SLOT_SIZE);
    Serial.println(c != '\0' ? F("saved") : F("empty"));
  }
  Serial.println(F("╚════════════════════╝"));
}

void listVariables()
{
  Serial.println(F("╔═══ VARIABLES ═══╗"));

  if (varCount == 0)
  {
    Serial.println(F("║ No variables    ║"));
  }
  else
  {
    for (int i = 0; i < varCount; i++)
    {
      Serial.print(F("║ "));
      Serial.print(vars[i].name);
      Serial.print(F(" = "));
      Serial.println(vars[i].value);
    }
  }

  Serial.println(F("╚═════════════════╝"));
}

void viewScript(int slot)
{
  Serial.print(F("╔═══ SCRIPT SLOT "));
  Serial.print(slot);
  Serial.println(F(" ═══╗"));

  if (ramScripts[slot].length() == 0)
  {
    Serial.println(F("║ (empty)"));
  }
  else
  {
    Serial.println(ramScripts[slot]);
  }

  Serial.println(F("╚═══════════════════════╝"));
}

void showSystemInfo()
{
  Serial.println(F("╔═══ SYSTEM INFO ═══════════╗"));
  Serial.print(F("║ Script slots: "));
  Serial.println(SLOT_COUNT);
  Serial.print(F("║ Slot size: "));
  Serial.print(SLOT_SIZE);
  Serial.println(F(" bytes"));
  Serial.print(F("║ Max variables: "));
  Serial.println(MAX_VARS);
  Serial.print(F("║ Max lines: "));
  Serial.println(MAX_LINES);
  Serial.print(F("║ Free RAM: ~"));
  Serial.print(freeRAM());
  Serial.println(F(" bytes"));
  Serial.println(F("╚═══════════════════════════╝"));
}

int freeRAM()
{
  extern int __heap_start, *__brkval;
  int v;
  return (int)&v - (__brkval == 0 ? (int)&__heap_start : (int)__brkval);
}

void showHelp()
{
  Serial.println(F("╔═══════════════ COMMANDS ═══════════════╗"));
  Serial.println(F("║ load <slot>     Load script to RAM    ║"));
  Serial.println(F("║ run <slot>      Execute script         ║"));
  Serial.println(F("║ view <slot>     View script            ║"));
  Serial.println(F("║ clear <slot>    Clear script           ║"));
  Serial.println(F("║ store <slot>    Save to EEPROM         ║"));
  Serial.println(F("║ restore <slot>  Load from EEPROM       ║"));
  Serial.println(F("║ list ram        Show RAM slots         ║"));
  Serial.println(F("║ list eeprom     Show EEPROM slots      ║"));
  Serial.println(F("║ list vars       Show variables         ║"));
  Serial.println(F("║ syntax          Show language syntax   ║"));
  Serial.println(F("║ examples        Show example scripts   ║"));
  Serial.println(F("║ info            System information     ║"));
  Serial.println(F("╚════════════════════════════════════════╝"));
}

void showSyntax()
{
  Serial.println(F("╔═══════════════ SYNTAX ═════════════════╗"));
  Serial.println(F("║ VARIABLES:                             ║"));
  Serial.println(F("║   let x = 10                           ║"));
  Serial.println(F("║   inc x          (x = x + 1)           ║"));
  Serial.println(F("║   dec x          (x = x - 1)           ║"));
  Serial.println(F("║                                        ║"));
  Serial.println(F("║ CONTROL FLOW:                          ║"));
  Serial.println(F("║   if x > 5                             ║"));
  Serial.println(F("║     ...                                ║"));
  Serial.println(F("║   endif                                ║"));
  Serial.println(F("║                                        ║"));
  Serial.println(F("║   for i = 0 to 10                      ║"));
  Serial.println(F("║     ...                                ║"));
  Serial.println(F("║   endfor                               ║"));
  Serial.println(F("║                                        ║"));
  Serial.println(F("║   while x < 100                        ║"));
  Serial.println(F("║     ...                                ║"));
  Serial.println(F("║   endwhile                             ║"));
  Serial.println(F("║                                        ║"));
  Serial.println(F("║ KEYBOARD:                              ║"));
  Serial.println(F("║   type \"Hello\"                         ║"));
  Serial.println(F("║   key ENTER                            ║"));
  Serial.println(F("║   hotkey CTRL SHIFT T                  ║"));
  Serial.println(F("║                                        ║"));
  Serial.println(F("║ MOUSE:                                 ║"));
  Serial.println(F("║   mouse move 10 20                     ║"));
  Serial.println(F("║   mouse click                          ║"));
  Serial.println(F("║   mouse click right                    ║"));
  Serial.println(F("║                                        ║"));
  Serial.println(F("║ OTHER:                                 ║"));
  Serial.println(F("║   wait 1000      (milliseconds)        ║"));
  Serial.println(F("║   print \"text\"                         ║"));
  Serial.println(F("║   print x        (variable value)      ║"));
  Serial.println(F("║   // comment                           ║"));
  Serial.println(F("╚════════════════════════════════════════╝"));
}

void showExamples()
{
  Serial.println(F("╔═══════════════ EXAMPLES ═══════════════╗"));
  Serial.println(F("║ Example 1: Hello World                 ║"));
  Serial.println(F("║   type \"Hello World\"                   ║"));
  Serial.println(F("║   key ENTER                            ║"));
  Serial.println(F("║                                        ║"));
  Serial.println(F("║ Example 2: Counter                     ║"));
  Serial.println(F("║   let count = 0                        ║"));
  Serial.println(F("║   for i = 1 to 10                      ║"));
  Serial.println(F("║     type \"Count: \"                     ║"));
  Serial.println(F("║     print i                            ║"));
  Serial.println(F("║     key ENTER                          ║"));
  Serial.println(F("║   endfor                               ║"));
  Serial.println(F("║                                        ║"));
  Serial.println(F("║ Example 3: Mouse Movement              ║"));
  Serial.println(F("║   for i = 1 to 5                       ║"));
  Serial.println(F("║     mouse move 50 0                    ║"));
  Serial.println(F("║     wait 100                           ║"));
  Serial.println(F("║   endfor                               ║"));
  Serial.println(F("║                                        ║"));
  Serial.println(F("║ Example 4: Conditional                 ║"));
  Serial.println(F("║   let x = 15                           ║"));
  Serial.println(F("║   if x > 10                            ║"));
  Serial.println(F("║     type \"X is large\"                  ║"));
  Serial.println(F("║   endif                                ║"));
  Serial.println(F("╚════════════════════════════════════════╝"));
}