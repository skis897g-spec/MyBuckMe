# MyBuckMe

Raises the BuckMe limit and tries to raise the pocket cash limit in GTA VI. Made for VISE, including LARP forks that use it (forks not yet confirmed). Experimental ASI plugin, version 0.2.0.

**Game version 1.0.2.1 only. Offline story mode.** The plugin refuses to load on other builds.

## What it does

- Raises the checking limit so the total reaches $2,000,000,000. 
- Tries to raise the $20,000 pocket cash limit.

## Status

- Working with both charecters: ATM deposits past $999,999,999, and spending.
- Not confirmed: pocket cash above $20,000.
- Known issue: ATM withdrawal stops working once the balance is past $999,999,999.
- Working in Chapters 4 and 5.

## Install

Back up your save first. Put `MyBuckMe.asi` in the folder your VISE/ASI plugins load from, then start the game. Messages starting with `MyBuckMe:` appear in `vise.log`.

## Build

`mybuckme.cpp` is built as a 64-bit Windows DLL, renamed to `.asi`. It needs `vise.h` from the VISE SDK (not included).

## Credits

Addresses and table layout learned from p0nx77's *Unlimited BuckMe Capacity*.
