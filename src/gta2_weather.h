/* GTA 2 Recompiled - WEATHER (ENHANCEMENTS > WEATHER, see gta2_weather.c). */
#ifndef GTA2_WEATHER_H
#define GTA2_WEATHER_H

/* render/gbh.c, the world's ambient of this frame: 1 = the weather changes it - k = factor per channel (r, g, b),
 * *sun = factor for the sun's strength; 0 = clear sky / OFF (nothing changes) */
int gta2_weather_light(float k[3], float *sun);

/* render/gbh.c, the world is drawn (before the glow and the HUD): rain, splashes, the fog's veil */
void gta2_weather_draw(void);

/* the lightning's flash now, 0..1 (added over the world after the glow) */
float gta2_weather_flash(void);

/* the WEATHER page's last line: what the weather is now ("NOW: RAIN") */
const char *gta2_weather_now_text(void);

#endif
