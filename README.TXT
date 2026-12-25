![Midipixels](assets/MidipixelsNoelBanner.jpg)

# MIDI PIXELS
### A MIDI player that makes music visible.

**What if you could watch a MIDI composition unfold, note by note?**

MIDI PIXELS is a lightweight Windows MIDI player built around a simple idea: **make MIDI activity visible in real time.**

Instead of displaying notes on a traditional piano roll, MIDI PIXELS represents musical activity as small coloured markers distributed along horizontal lines. Each line corresponds either to a MIDI file track or to one of the 16 MIDI channels.

The result is a graphical view of a musical performance as it happens — another way to explore, understand and enjoy MIDI files.

## Two complementary display modes

### TRACK MODE
One horizontal line per MIDI file track. This view makes it possible to follow the structure of an arrangement and see how its different musical parts unfold.

### MIDI MODE
One horizontal line for each of the 16 MIDI channels, with channel numbers and instrument program names. This view focuses on the actual MIDI channel activity.

## More than just note markers

MIDI PIXELS also provides a visual representation of several MIDI controls:

- **Note pitch:** horizontal marker position represents MIDI note height, across a range of up to ten octaves.
- **Velocity:** marker appearance reflects the played notes.
- **Sustain:** sustained notes remain visible with reduced intensity.
- **Pitch Bend:** small extensions around note markers indicate pitch-bend movement.
- **Expression (CC11):** displayed at the left of each track in TRACK MODE.
- **Pan (CC10):** stereo position is represented by a small slider.

The twelve pitch classes can be assigned individual configurable colours.

Basic musical information remains visible during playback: track count, PPQ resolution, tempo, time signature, current measure, elapsed time and total duration.

## Designed to stay simple

The interface brings together file loading, information, settings and the essential transport controls: STOP, PAUSE and PLAY.

MIDI PIXELS is developed as a portable Windows application, with its configuration and supporting data kept alongside the executable.

## Screenshots

The project documentation and screenshots are included in the downloadable package.

## Download

See the **Releases** section for the latest available Windows package.

## Project

MIDI PIXELS is an independent project by **Claude-Samuel LEVINE**.

The project combines a long-standing interest in music, MIDI, computer interfaces and visual experimentation.

Version: **0.604**  
Initial project repository created in November 2026.

---

# MIDI PIXELS — en français

### Un lecteur MIDI qui rend la musique visible.

Et si l'on pouvait regarder une œuvre MIDI prendre forme, note après note ?

MIDI PIXELS est un lecteur MIDI pour Windows conçu autour d'une idée simple : **représenter visuellement l'activité musicale pendant la lecture.**

Les notes deviennent de petits marqueurs colorés, disposés sur des lignes horizontales. Chaque ligne représente soit une piste du fichier MIDI, soit l'un des 16 canaux MIDI.

Le logiciel propose deux modes complémentaires :

- **TRACK MODE :** une ligne par piste du fichier MIDI.
- **MIDI MODE :** une ligne par canal MIDI, avec son numéro et son programme instrumental.

La visualisation ne se limite pas aux notes : elle reflète également plusieurs contrôleurs MIDI, dont Sustain, Pitch Bend, Expression (CC11) et Pan (CC10). Les douze classes de notes disposent de couleurs configurables.

Les informations essentielles du morceau restent visibles pendant la lecture : nombre de pistes, résolution PPQ, tempo, métrique, mesure en cours et durée.

MIDI PIXELS est un projet indépendant de **Claude-Samuel LEVINE**, développé sous Windows dans une forme portable.

**Version actuelle : 0.604**  






















-----------------------------------------------------------------------------------------------------------------------

MIDI PIXEL

CURRENT BETA BUILD
VISTA12HEURES v0.306 improves side-text encoding detection: UTF-8 (with or without BOM) is decoded as UTF-8, while legacy Windows ANSI text is detected and decoded using the active Windows code page. MIDI INFO now labels the first text section simply TEXT, without the raw 0x01 event code.


BETA v0.2 adds three compact custom window controls (minimize, fullscreen toggle, close) and persists the fullscreen/windowed state in SETTINGS.INI as WindowsState. Window button color is configurable through WindowButtonsColor.


BETA v2.01 adds an optional compact MINI window. The standard NORMAL window remains the default and keeps its existing layout. MINI shows the sixteen MIDI channels as sixteen one-pixel guide lines, with active notes rendered as single pixels across the 128-note range. A NORMAL button beside the mini display restores the previous window size and position. The mode is temporary and does not alter the saved normal-window geometry.


v2.01 MINI layout refinement: MINI is the lower transport base of the original player, not a separate tiny floating window. It retains the original window width and bottom screen anchor; its top edge is calculated from the saved normal rectangle by subtracting ProgressHeight plus the fixed transport-zone height. The progress bar, transport commands, mini 16-channel display, NORMAL return button and footer remain together in this compact base.

 
VERSION HISTORY NOTE — The source and archive labels briefly used “v2.01” after v0.2. This was a numbering mistake during development, not a separate major-version branch. Development resumes with v0.202; the earlier archive filenames may be renamed locally to keep the user's archive sequence consistent.
 
v0.202: MINI display refinement. The compact transport base now shows only the 16 rows of active-note pixels (no guide lines and no NORMAL button). Clicking the mini display itself restores the full normal window. The original normal display remains unchanged.


v0.203: MINI channel order now matches the normal channel display (channel 16 at the top, channel 1 at the bottom). Active-note pixels refresh during playback in real time; the mini display and its progress/time strip are invalidated in their actual compact-window coordinates.


v0.204: MINI note updates now invalidate only the individual 1x1 note pixel, rather than the whole mini display, reducing frame and background flicker. Added the MidiLinearControlsColor RGB setting for the Expression (CC11) bars and Pan (CC10) indicators shown at the left of tracks in TRACK MODE.


v0.205: Corrected MINI pixel invalidation coordinates so the invalidated 1x1 rectangle exactly matches the drawn note pixel (including the one-pixel inset inside the mini frame). Vertically centered the mini display within the fixed transport zone.


v0.206: Added configurable SharpPixelShift vertical offset for sharp-note pixels (C#, D#, F#, G#, A#) in both MIDI and TRACK display modes. The default is 1 pixel; set SharpPixelShift=0 for the original aligned display. MINI display background now uses the same Background color as the main window.


v0.3: Added a reusable full-height side panel. Clicking the MIDI PIXEL footer label opens MIDIPIXELS.TXT, clicking the version opens history.TXT, and clicking cslevine+IA opens the looping auteurs.GIF animation. These files are read from the executable folder and remain externally editable. The panel width is configurable with InfoWindowWidth (default 350 pixels). Animated GIF playback uses Windows GDI+.
