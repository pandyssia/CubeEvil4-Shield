# Code review with many small agents

What worked and what did not, from 18 Haiku agents on 2026-12-14 (`code-read` throughout).

## Method that worked

1. **I list the places, the agents judge them.** One agent gets one patch or one file and one yes/no question.
2. **Put the project's own facts in the prompt.** The first batch missed that every picture ends with `GXDrawDone`, and about half of its 30-odd "risks" were false alarms because of it.
3. **Fixed answer format:** `RISK|NO RISK|UNSURE`, file and line, a real quote, one sentence. "Unsure" must name the line that would settle it.
4. **Check every claim against the code** before acting. In the first batch no claim survived; in the second the only real one was a known bug.
5. **Calibrate on a known bug.** Two agents were given the layer thread's code before the `drain()` fix (`59d0da85`) and both found the pointer overwrite; two given the current code found nothing. That is the evidence for trusting a clean result, not proof.

## Where it is useful

Enumeration and "is X done before Y" questions; one small file or excerpt (about 10 KB) per agent; two agents with different focus on the same excerpt.

## Where it is not

Whole-project sweeps, numeric exactness, and anything that needs a fact the prompt does not give. Game code written for the GameCube's lagging graphics chip is already safe for a lagging layer; only code the port added needs checking.

## Results so far

Findings: [gp-thread-design.md](gp-thread-design.md), "Code-read check of the game side". The layer thread's own code reviewed clean by two agents.
