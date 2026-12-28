# MAZ FX port (from Carrom_Maz_Fx_clean)

Added to the native engine (jni/MazFx.h + hooks in jni/Main.cpp, preview pictures in jni/FxThumbs.h):

- Visuals: Line Thickness slider (id 28)
- Custom tab: Smart Line Colours toggle (35, off by default), My Pucks Are (29), Striker / My Pucks / Opponent Pucks / Queen colour (30-33)
- Effects tab: Trail Style (44: Verdant, Burst, Wanderlust), Trail Length (39), Custom Trail Colour (38),
  Pocket Effect (45: Jade Echo, Mystic, Spectral), Pocket Effect Size (41), Custom Spark Colour (40)

Not ported: "Prediction Refresh" (id 34). It only throttled the old external core; the in-source engine already caches its preview.
