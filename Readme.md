# meaty-skeleton

This repo is a continuation of the genesis branch, and thus will be aptly named: **exodus**.

Since it's inception, I've managed to build a similar kernel for the raspberry pi. While it currently only supports the Zero, it was time to merge to two projects into one.


### Goals
The goals for this project remain largely the same, but now with the benefit of being able to build an "almost" identical playground for either a pc or a raspberry pi. Clearly, the machines share a large amount of properties. At the same time, they are vastly different in other ways. The idea is to abstract most of that away.

The true goal is, as it always has been, to have fun!

> **Note on AI**  
  Yes, I have had many, many conversations "about" my code with ChatGPT (free edition). And while it sometimes gave me clear working examples, they were just that: examples. I did not use it to have it **write my code** for me, I used it to **teach me to write better code** and learn a few things about C in the process. In this regard, ChatGPT has been a great tool to deliver knowledge where I wanted it to be: in "my" head and in "my" code.<br>
  The conversations have been, are, and always will be in the sense that "I" want to become a better developer.


### Changes

- The introduction of 6502 emulation capabilities  
  For years, I have maintained a very crappy 6502 cpu implementation, and after a lovely week of messing about, it now passes [Klaus Dormann's functional tests](https://github.com/Klaus2m5/6502_65C02_functional_tests) with flying colors. 
  - PIA emulation Apple I style
  - VDG emulation (somewhat modeled after the MC6847) 256x192x1
- Improved memory copying  
  After finding [this article](https://stackoverflow.com/questions/56787673/how-can-i-implement-a-fast-copying-function-like-memcpy) on the subject, I discovered a tiny trick that fixed slow framebuffer copying using memmove. I was using a byte-wise loop (like in the article), and by simply adding `restrict` to both pointers, the call is reduced to a call to memcpy. Why is this so important you may ask? Well, we don't have memcpy, but gcc has one ;), and it decides to just include that instead.  
  This one change speeds up memory copies on the Zero with several factors.


### Targets
The root Makefile replaces the original build scripts into specific targets.

| Target | Deps | Description |
|--|--|--|
| all | iso qemu | Builds everything and runs qemu |
| headers | - | Installs kernel headers in sysroot |
| build | headers | Builds the kernel |
| clean | - | Cleans up all build artifacts |
| reset | - | Resets file permissions, useful i.c.w. WSL |
| qemu | exodus.iso | Run qemu with the exodus.iso image |


### Todo

This will contain an endless list of things to add or work on.

- [ ] Generalize common headers vs arch specific headers
- [ ] Generalize kernel entry and setup
- [x] Improve the method for fb_rect

### Known Bugs

```java
try {
	// Buckle up, it's gonna be a bumpy ride
	...
} catch (SQLException e) {
	// Basically, without saying too much, you're screwed. Royally and totally.
} catch (Exception e) {
	// If you thought you were screwed before, boy have got I news for you!!!
}
```
