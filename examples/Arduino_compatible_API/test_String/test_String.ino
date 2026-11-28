#include <Arduino.h>

void check(const char *label, bool ok) {
  Serial.print(label);
  Serial.print(": ");
  Serial.println(ok ? "OK" : "FAIL");
}

void setup() {
  Serial.begin(115200);
  while (!Serial)
    ;

  Serial.println("String test");

  String a = "Hello";
  String b = String(", ") + "world" + String('!');
  String c = a + b;
  Serial.println(c);
  check("concat", c == "Hello, world!");

  String num = String(42) + " / " + String(3.14, 2);
  Serial.println(num);
  check("numeric concat", num == "42 / 3.14");

  check("length", c.length() == 13);
  check("charAt", c.charAt(0) == 'H');
  check("indexOf", c.indexOf("world") == 7);
  check("substring", c.substring(7, 12) == "world");
  check("startsWith", c.startsWith("Hello"));
  check("endsWith", c.endsWith("!"));

  String upper = c;
  upper.toUpperCase();
  Serial.println(upper);
  check("toUpperCase", upper == "HELLO, WORLD!");

  String spaced = "   trim me   ";
  spaced.trim();
  check("trim", spaced == "trim me");

  String replaced = c;
  replaced.replace("world", "there");
  Serial.println(replaced);
  check("replace", replaced == "Hello, there!");

  String n = "12345";
  check("toInt", n.toInt() == 12345);

  String f = "3.5";
  check("toFloat", f.toFloat() > 3.49f && f.toFloat() < 3.51f);

  // lastIndexOf() with a place to search back from, as Arduino's WString:
  // a char from fromIndex down (-1 if fromIndex is past the end), a
  // substring starting at or before fromIndex (clamped to the end)
  String t = "abcabc";
  check("lastIndexOf(ch)", t.lastIndexOf('b') == 4);
  check("lastIndexOf(ch, from)", t.lastIndexOf('b', 3) == 1 && t.lastIndexOf('b', 4) == 4);
  check("lastIndexOf(ch, past end)", t.lastIndexOf('b', 6) == -1 && t.lastIndexOf('z', 5) == -1);
  check("lastIndexOf(s)", t.lastIndexOf("bc") == 4);
  check("lastIndexOf(s, from)", t.lastIndexOf("bc", 3) == 1 && t.lastIndexOf("bc", 4) == 4 && t.lastIndexOf("abc", 0) == 0);
  check("lastIndexOf(s, past end)", t.lastIndexOf("bc", 100) == 4 && t.lastIndexOf("", 3) == -1);

  // as the IDE's 08.Strings/StringIndexOf example calls it
  String html = "<UL><LI>item<LI>item<LI>item</UL>";
  int lastBracket = html.lastIndexOf('<');
  check("lastIndexOf(\"<\", int)", html.lastIndexOf("<", lastBracket - 1) == 20);

  // range-based for, through begin()/end()
  String copy;
  for (char ch : t)
    copy += ch;
  int n_empty = 0;
  for (char ch : String()) {
    (void)ch;
    n_empty++;
  }
  check("range for", copy == t && n_empty == 0);
}

void loop() {
}
