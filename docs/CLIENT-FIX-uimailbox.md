# Client fix: uimailbox.py SetHyperLinkImpossible call

The archive's client (owsap 6.4.2) ships `uimailbox.py` whose compose window dies
on load:

```
TypeError: SetHyperLinkImpossible() takes exactly 2 arguments (1 given)
```

## What is wrong

`ui.py` defines the method as

```python
def SetHyperLinkImpossible(self, is_possible):
```

so it takes one argument after `self`. The archive's `uimailbox.py`, line 911, in
`__BindEvent`, calls it with none:

```python
self.message_editline.SetHyperLinkImpossible()
```

`__BindEvent` runs from `__LoadWindow`, before any send logic, so the whole client
aborts the moment the write-mail window opens. Nothing about the send path can be
tested until this is fixed.

## What is right

The pair the user fixed (`packtest/rootb5`, `packtest/neg2`) carries:

```python
self.message_editline.SetHyperLinkImpossible(True)
```

The only difference is those four bytes: the archive's file is 72,862 bytes
(sha256 `E5145FEBF1DE9E46…`), the fixed one 72,866 bytes
(sha256 `D458E82EEBD5ACC5…`).

## Where the broken copies live

The archive keeps the file loose in the client tree as well as inside the pack, and
all three loose copies are the broken one:

- `full_client\pack\root\uimailbox.py`
- `Pack\root\uimailbox.py`
- `Srcs\Client\Binary\pack\root\uiMailBox.py`

Note the lowercase `m`: the file is `uimailbox.py`, so searches for `uiMailBox.py`
find nothing.

## What the pack step does about it

`scripts/pack-pair.ps1` runs `Invoke-MbFix` on every run, after the pack is
unpacked and before it is repacked:

1. if the unpacked pack's copy still calls `SetHyperLinkImpossible()`, replace that
   call with `SetHyperLinkImpossible(True)` - a byte-level replacement, so line
   endings and encoding are untouched;
2. overwrite every loose copy of `uimailbox.py` in the client tree with the fixed
   bytes, logging each path's sha before and after;
3. copy the fixed file into the run's shots directory so it is published with the
   results as `uimailbox-fixed.py`.

The `mbfix|` lines in the report say what each copy was and what it became, so any
client we hand over can be checked against `D458E82EEBD5ACC5`.
