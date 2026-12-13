/* Writable file and sound contributions in original link order. */
#include <stdint.h>

#pragma data_seg(".data$FILE_SOUND_A")
char g_fileVersion[] = "File 1.00.0";
char g_fileTextReadMode[] = "r";
char g_fileUpdateMode[] = "rb+";
#pragma data_seg()

#pragma data_seg(".data$FILE_SOUND_B")
char g_soundVersionBeforeState[] = "1.00.1";
int32_t g_soundInitialized = -1; /* VA 0x004BA7A4 */
char g_soundVersionAfterState[] = "1.0.1";
#pragma data_seg()

#pragma data_seg(".data$FILE_SOUND_C")
int32_t g_cdPlayEndFrame = 0; /* VA 0x004BA7B0 */
int32_t g_cdLastLengthRaw = 0; /* VA 0x004BA7B4 */
char g_cdTrackPosCommandA[36] = "status cdaudio position track XXX"; /* VA 0x004BA7B8 */
char g_cdSeekCommand[32] = "seek cdaudio to 00:00:00"; /* VA 0x004BA7E0 */
char g_cdTrackPosCommandB[36] = "status cdaudio position track XXX"; /* VA 0x004BA800 */
char g_cdPlayCommand[40] = "play cdaudio from XX:XX:XX to XX:XX:XX"; /* VA 0x004BA828 */
#pragma data_seg()
