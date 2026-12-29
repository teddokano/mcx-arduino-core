# Let the Elves See the Shoes: Feedback Design for a Coding Agent on Real Hardware

December 26, 2026 · OKANO Akifumi

*[日本語版はこちら (Qiita)](https://qiita.com/teddokano/items/1631cc3176f9f8328ad1)*

![An elf on a shoemaker's bench inspects a circuit board with a magnifying glass; the board has jumper wires and a lit LED](img/elves/cover.png)

In the Grimm tale, a poor shoemaker cuts his leather in the evening, goes to bed, and finds beautiful shoes in the morning. Elves made them while he slept.

Working with a coding agent, an AI that writes and runs code for you, feels a little like that. My elf works in the daytime, though, and it talks with me about the design. And it has a problem the elves never had: it cannot see the shoes. When the code runs on a microcontroller, the result happens out on my desk. An LED may blink perfectly, and the agent knows nothing about it.

If this were a web or PC project, the agent could write the code and test it in the same place. With a microcontroller, the code only really runs on the board. However skilled the elf is, it cannot sew good shoes with a blindfold on.

So my job changed. I spend less time cutting leather and more time arranging the workshop, so that the elf can inspect its own work. In plain words: I build ways for the hardware to tell the agent what really happened. That is what I mean by feedback, and this article is about how to design it.

The workshop is [mcx-arduino-core](https://github.com/teddokano/mcx-arduino-core), my personal project that lets you program NXP’s FRDM-MCX boards from the Arduino IDE. From August to early November 2026, working with Claude Code, it went through 19 releases and grew from one supported board to five.

I will start with three debugging stories, and then show what made them possible.

## Who does what

The agent, Claude Code, runs on my computer. It can edit files, run commands and read what they print. The board is connected to the same computer with a single USB cable, which carries everything: flashing, debugging and serial output.

Many people think of Claude Code as a tool for the terminal. I do not use it that way. I use it inside the Claude desktop app, as a chat: I write what I want in ordinary sentences, and the agent runs the commands. I did all the work in this article like that, without opening a shell myself.

So when I ask for something in the chat, the agent can go around this circle without me:

1. Change the code and build it.
2. Flash it to the board.
3. Read the serial output, where a test sketch (an Arduino program) prints `OK` or `FAIL`.
4. If something is wrong, attach a debugger (GDB) and look at registers and memory.
5. Go back to step 1.

I do not type these commands, and I do not copy the results back. My part is what the agent cannot reach: plugging in boards, moving wires, and looking at a signal with an instrument. And I decide what we want.

In the stories below, “the agent” always means that it did the work by itself, on the real board. Its quotes are translated from Japanese.

## Story 1: Forty minutes without me

The fifth board was the FRDM-MCXC444. It has a different CPU core and different peripherals from the other four.

This was not a cold start. While adding the earlier boards, we had written down how to add a new one, and gathered the documents the agent would need to judge a result or look into a problem. The fifth board was a chance to see how far that preparation could take us.

By the day before, the agent had prepared the code without any hardware. I had put the chip’s reference manual and data sheet where it could read them, and by checking its code against them it had already found and fixed three bugs. Everything compiled. But nothing had ever run on a real board.

That was the job for this day: the first run on real hardware. I plugged the board in and typed one sentence: “I connected the C444.”

That was my whole contribution. Everything from here to the end of this story was done by the agent.

It found the board and flashed a bring-up sketch: a test program that checks the basic functions of a new board one by one and prints the results. The flash succeeded, but nothing was printed. It flashed the board again and waited.

> **Agent:** It has been a minute since the second flash, and there is still nothing on the serial port. I’ll work out whether the problem is my logging or the board.

It checked its own logging first. The logging was fine, so the program on the board had to be stuck somewhere. To see how far it got, the agent attached GDB. The usual way is to set breakpoints, places where the program should stop. But the chip itself limits how many you can use at once, and the agent ran into that limit.

> **Agent:** The Cortex-M0+ has only two hardware breakpoints. I’ll try again with just `setup()` and `HardFault`.

Those two breakpoints were enough to find the crash. `HardFault` is where the processor goes when something has gone badly wrong, and the board was ending up there the first time the sketch configured a pin. The reason: only one of the GPIO ports had been given a clock, and touching a port without a clock crashes the chip. The agent fixed that, and the board started to run.

Now that it could run, it could show the next problem. The agent flashed the board, read the output, found the cause, changed the code, and flashed again. These are some of the bugs it worked through:

- **Pins did nothing.** Each pin has a number that selects its function. On the other four boards, 0 means GPIO. On this chip, 0 means “disabled” and GPIO is 1.
- **A 10 µs delay took 56 µs.** The code used floating-point math, and this CPU has no hardware for it. The agent rewrote the delay to count timer ticks.
- **I2C ran far too fast.** Two arguments of a vendor function were in the opposite order from a similar function used on the other boards.
- **SPI ran at half speed.** Two old mistakes had been cancelling each other out: one doubled the speed and the other halved it. The agent had fixed the first one the day before, so now the second one showed.

It also caught a mistake in its own way of working.

> **Agent:** The build had failed. My previous command filtered the output with `sed`, and that hid the “BUILD FAILED” message too. Let me look at the error.

In the end, the agent had found and fixed eight bugs, and all 37 checks passed. By itself it had built the code 15 times, flashed the board 14 times and run 90 commands, in 40 minutes and 27 seconds. After that first sentence I did nothing: I typed no hints and approved no commands.

Compare the two days. With the manual and the compiler, the agent found three bugs. With the real board, it found eight more in code that already compiled. The difference was that the hardware could now answer. **An agent can take on as much as it can check.**

## Story 2: The byte that would not leave

The second story is about a board that worked, and then stopped.

A demo on another board, the FRDM-MCXN947, reads temperature sensors over I3C, the successor to I2C. Four of the five boards have [I3C built into the chip](https://github.com/teddokano/mcx-arduino-core/blob/main/docs/advanced/advanced_r01lib_i3c.md), and this demo shows something that I2C cannot do: the **in-band interrupt**, or IBI. An I2C sensor that wants attention needs an extra wire to the microcontroller. An I3C sensor can ask for it on the same two wires that carry the data. In the demo, a sensor sends an IBI when it gets warmer than a set limit.

After about two and a half minutes the readings stopped, although the LED kept blinking. I reported this to the agent and left the board as it was.

Many of us would press RESET here. But a reset also erases the evidence. The agent attached the debugger to the frozen board without resetting it, and looked eight times at which instruction the processor was running. All eight times it was inside the same interrupt handler, the function that runs when the I3C hardware asks for attention.

The registers explained why. One received byte was sitting in the I3C buffer. The hardware kept calling the handler to say “there is data”. The handler was not expecting any, so it returned without reading it. Then the hardware called again, forever, and the main program never got a turn.

I suspected our latest change. The agent tested that: it built the same demo with the previous release and let it run. That one froze too, so the bug was older.

Next it tested its own explanation. If that one byte was really the whole problem, then removing it should bring the board back to life. So the agent read the byte out through the debugger.

> **Agent:** The byte was 0x10, and the interrupt stopped the moment I read it. I’ll check whether the sketch has started moving again.

It had. The temperatures were coming out again, with no reset.

To learn how the byte got there, the agent added a small recorder to a scratch copy of the library and ran the demo until it happened again. The record showed that a sensor had sent an IBI, and that it had been received correctly. But after the next ordinary two-byte read, a third byte was left that nobody had asked for. The fix we chose was simple: if a byte is left over like that, throw it away.

Then came the most useful lesson of the whole project. With the fix in place, the demo ran for 15 minutes without freezing. That sounds like success. But the agent had also counted how often the fix had actually done something, and the answer was zero. The extra byte had simply not appeared during those 15 minutes. The test had proved nothing.

So the agent wrote a new sketch that leaves a byte behind on purpose. With the fix, the board survived 20 times out of 20. With the fix removed, it froze on the first try. Now we knew. That sketch is part of the repository, so the bug cannot come back unnoticed.

What did I do in this story? I reported the problem, warmed a sensor with my finger to make it send IBIs, and decided which fix to use.

## Story 3: Two wires that never moved

The third story is about a time when the agent got stuck.

Another I3C sample worked on one board and failed on another. I asked the agent to find out why. It worked by reading the code, and it had two theories:

1. **Initialization order.** Perhaps some objects in the program were being set up in the wrong order. The agent found a reason in the code why this should be safe, and dropped the theory.
2. **Missing pull-up.** I3C lines need a pull-up, something that holds them HIGH when nobody is talking. The agent found a pin that controls the pull-up and seemed not to be set up. This explained every symptom, so it wrote a fix. Nothing changed.

This is the dangerous moment. Without a new fact, an agent can go on producing reasonable theories forever.

So I connected a logic analyzer to the two I3C lines and reported what I saw: “SDA and SCL stay HIGH and never move.”

That one fact settled two things. The lines were HIGH, so the pull-up was working, and the second theory was dead. And the lines never moved, so the I3C hardware was not even trying to talk. It had to be disconnected from the pins.

It was. On that board, a second serial port uses the same two pins. The sketch never used that port, but the library created it automatically at startup, and it took the pins away from I3C. Which of the two got the pins depended on which was set up last. In other words, it was about initialization order after all. The first theory had been dropped too early.

Before changing the library, the agent confirmed this with a small experiment: it changed the sketch so that I3C was set up last. The sample worked.

My lesson from this: when an agent is stuck, do not ask it for a better theory. Give it a new fact. Measure one waveform, or hand over one log.

## Three loops

The three stories look different, but in each one something came back from the real world and changed what the agent did next. I think of this as three loops:

- **Check** (Story 1). Build, flash, run, read the result, fix. When every step gives an answer the agent can read, this loop turns without me.
- **Investigate** (Stories 2 and 3). A theory has to meet a measurement. The agent can take many measurements by itself with a debugger. For some, it needs my hands and my instruments.
- **Remember.** An agent forgets the details when a conversation ends. So a failure has to be turned into something that stays: a written rule, an automatic check, or a test like the one at the end of Story 2.

The rest of this article is about building these loops.

![Three loops: check (build, flash, run, read), investigate (theory, measure, supported or not), and remember (failure becomes a rule, check or test for the next task)](img/elves/three_loops.png)

*Figure 1. The three loops. The highlighted steps are where the real hardware answers.*

## Let the board measure itself

The first loop needs tests that the agent can read. “Look at the LED” does not work. The cheapest solution is the board you already have: connect an output pin to an input pin with a jumper wire, and the board can measure its own signal and print the result.

Here is a complete example. Put a wire between pins 6 and 7 of an Arduino-compatible board:

```cpp
int failCount = 0;

void check(const char *label, bool ok) {
  Serial.print(label);
  Serial.println(ok ? ": OK" : ": FAIL");
  if (!ok)
    failCount++;
}

void setup() {
  Serial.begin(115200);
  pinMode(7, INPUT);

  tone(6, 1000);  // 1 kHz: 500 us HIGH, 500 us LOW
  unsigned long width = pulseIn(7, HIGH, 100000UL);
  noTone(6);

  Serial.print("measured us = ");
  Serial.println(width);
  check("pulse is about 500 us", width > 450 && width < 550);

  if (failCount == 0) {
    Serial.println("ALL OK");
  } else {
    Serial.print(failCount);
    Serial.println(" FAILED");
  }
}

void loop() {}
```

Pin 6 makes a signal, pin 7 measures it, and the sketch says whether the result is right. My real tests are longer, but they all have this shape.

Tests like this, called loopback tests, are much older than AI. What is new is the reader: the result now goes to an agent that can act on it.

A board package has to offer many features, because its users want to do many different things, and each of them has to be tested before a release. At first I had one sketch for each feature, so I was changing wires all the time. When I asked for something more efficient, the agent suggested grouping the tests by wiring: everything that can be checked with the same wires goes into one sketch. On the FRDM-MCXA153, seven jumpers and three sketches now cover 117 checks. Four of those jumpers connect neighboring pins, D0 to D7, so I made a small plug that puts all four in with one push. I set up the wiring once, and the agent does the rest.

![FRDM-MCXA153 board on a desk, with a home-made plug joining pins D0 to D7 in pairs and a yellow wire running across the board from D8 to PWM0](img/elves/jumpers_photo.jpg)

*Figure 2. The real thing. In front, the home-made plug joins D0-D1, D2-D3, D4-D5 and D6-D7. The long yellow wire connects PWM0 and D8.*

![FRDM-MCXA153 board with five jumper wires: D0-D1, D2-D3, D4-D5, D6-D7 and PWM0-D8](img/elves/jumpers_diagram.png)

*Figure 3. The same five jumpers as a diagram. (The other two are for SPI.) The D6-D7 wire is the one used in the code above.*

A board can also create situations that are hard to arrange by hand. Three examples:

- **Playing a broken device.** What happens if an I2C device holds the clock line LOW and never lets go? We had no broken device, so a spare pin on the same board plays one. It grabs the clock line in the middle of a transfer, and the test checks that the library gives up after a time limit instead of hanging.
- **Failing at the worst moment.** What if the board resets while it is saving data? The test makes the board reset itself 1,000 times during writes and checks that earlier data survives. This found a real bug: a reset at the wrong moment could leave the board unable to start.
- **Pushing before looking.** Many chips have a small built-in resistor that pulls a pin HIGH or LOW. To test it, the sketch first drives the pin to the opposite level, lets go, and checks that the resistor brings it back. The next sections show why simply reading the pin is not enough.

## Write for a reader who takes you literally

Once the reader of a test log is an agent, the log has to be written for it. We settled on three habits, each after a result had been misread:

1. **Print the measured value, not only the verdict.** For example, `requested=10 measured=14 us` means that we asked for a 10 µs delay and got 14 µs. Even if the check passes, the agent can see that it was close.
2. **Put the overall verdict on the last line.** `ALL OK` or `3 FAILED`, always in the same place.
3. **Report silence.** If no verdict arrives within 60 seconds, the log says so. Otherwise an empty log looks like a log with no failures.

A good log also shows the pattern of a failure. This is a real one, shortened. `Serial1` is the board’s second serial port, tested with a wire from its output to its input:

```text
=== Release check 11: Serial1 + fast-GPIO checks (D0-D1, D2-D3 jumpers) ===
Serial1 basic loopback: FAIL
write(uint8_t) returns 1 and round-trips: FAIL
write(const char*) returns strlen and round-trips: FAIL
...
38 FAILED
```

Thirty-eight failures look like a disaster. But the agent saw that all of them were `Serial1` checks, while the checks that used a different wire had passed. It concluded that the `Serial1` wire was probably missing and asked me to look. It was right: I had not connected it. I put the wire in, the agent ran the test again, and all 76 checks passed.

This happens more often than I would like. In one release, I forgot or misplaced a jumper seven times. So we have a rule now: when every check on the same wire fails together, suspect the wire before the code.

## When the feedback is wrong

A test is a sensor. If the sensor is broken, the agent still trusts it, and works quickly in the wrong direction. This has happened to us in three ways.

**The test could not fail.** The agent wrote a test for one of those built-in resistors, the kind that pulls a pin LOW. It read a pin with nothing connected and expected LOW. The test passed for days. In fact the resistor had never been switched on: an unconnected pin on this chip just happened to read LOW. That is why our tests now push the pin the other way first.

**The test was changed to match a bug.** On this chip, some pairs of PWM pins share one timer. When the frequency of one pin was changed, the output of its partner became wrong. The agent decided that this was how the hardware works, and changed the test to accept it. When it measured again, the numbers did not fit that explanation either. It took back its conclusion and found a real bug in our library.

**I gave it a false signal.** While checking a waveform, I pressed RESET every time I moved a probe. That restarted the program, so I could see the signal again from the beginning. To the agent, the board was resetting for no reason, and it started to investigate. I had to explain that the cause was me.

The first two are the same trap as the 15 quiet minutes in Story 2: a test that says OK without proving anything. Test-driven development has an old rule for this, and it matters even more with an agent: see the test fail before you trust it.

## What the shoemaker still decides

The agent is free to change code on a development branch without asking me. If it makes a mistake there, we can undo it. Publishing is different. Pushing to GitHub and making a release are hard to take back, so the agent waits until I say so.

I learned to draw this line the hard way. Once I pasted a review of my release notes into the chat and added one vague word, something like “handle this”. The agent took it as permission and pushed a change to a branch that was already public. Now we have a written rule: a question is not approval.

That rule lives in the notes the agent keeps in its memory for this project. Many others live in a file called `CLAUDE.md`, which the agent reads at the start of every conversation. This is the third loop, the one that remembers. It has a cost, because the whole file is loaded before any work begins, and the agent can only hold so much text at once. Mine once grew to 579 KB. What helped me cut it down was a better question: not “do we still use this?” but “does the agent need this every time?”

## What I cannot claim

- **Forty minutes is not a benchmark.** I did not time the same work done by hand, and the fifth board gained a lot from the first four.
- **A board cannot check everything about itself.** It makes a signal and measures it with the same clock. If that clock is wrong, both sides are wrong together, and some checks will still pass. You sometimes need a separate instrument.
- **Tests find bugs only in the code they run.** When the agent compared every pin setting with the manual, line by line, it found two errors that no test had reached.
- **I still do not know where the extra byte in Story 2 came from.** We can survive it now, but we have not explained it.

## Your workshop

I did not start with this design. I had ideas, tried them with the agent, and kept what worked. Only later did I learn that many of them already had names.

If you want to try this on your own project, start with these questions:

1. Can the agent build, flash and read the result by itself?
2. Do your tests answer in text, including “no answer”?
3. Have you seen each test fail?
4. When the agent is stuck, what new fact can you give it?
5. Which actions must wait for you?

The shoemaker’s elves worked at night, while he was not looking. Mine works in the daytime, beside me, and together we have made shoes that I could not have sewn alone. But the shoemaker never had to ask whether his elves could see. We do. Before you hand over the leather, make sure your elf can see the shoes.

---

*All the test sketches are in [examples/release_check](https://github.com/teddokano/mcx-arduino-core/tree/main/examples/release_check). This article is based on my feature in the Japanese magazine Interface (CQ Publishing, February 2027 issue). The English was drafted with AI from my original manuscript and the project’s records, and I reviewed it.*
