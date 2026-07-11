#include <arch/i386/sound.h>
#include <arch/i386/sb16.h>
#include <arch/i386/sysio.h>
#include <arch/i386/timer.h>

#include <stddef.h>
#include <stdlib.h>
#include <math.h>

static const double_t NOTES[NUM_OCTAVES * OCTAVE_SIZE] = {
	// O1
	32.703195662574764,
	34.647828872108946,
	36.708095989675876,
	38.890872965260044,
	41.203444614108669,
	43.653528929125407,
	46.249302838954222,
	48.99942949771858,
	51.913087197493056,
	54.999999999999915,
	58.270470189761156,
	61.735412657015416,

	// O2
	65.406391325149571,
	69.295657744217934,
	73.416191979351794,
	77.781745930520117,
	82.406889228217381,
	87.307057858250872,
	92.4986056779085,
	97.998858995437217,
	103.82617439498618,
	109.99999999999989,
	116.54094037952237,
	123.4708253140309,

	// O3
	130.8127826502992,
	138.59131548843592,
	146.83238395870364,
	155.56349186104035,
	164.81377845643485,
	174.61411571650183,
	184.99721135581709,
	195.99771799087452,
	207.65234878997245,
	219.99999999999989,
	233.08188075904488,
	246.94165062806198,

	// O4
	261.62556530059851,
	277.18263097687202,
	293.66476791740746,
	311.12698372208081,
	329.62755691286986,
	349.22823143300383,
	369.99442271163434,
	391.99543598174927,
	415.30469757994513,
	440,
	466.16376151808993,
	493.88330125612413,

	// O5
	523.25113060119736,
	554.36526195374427,
	587.32953583481526,
	622.25396744416196,
	659.25511382574007,
	698.456462866008,
	739.98884542326903,
	783.99087196349899,
	830.60939515989071,
	880.00000000000034,
	932.32752303618031,
	987.76660251224882,

	// O6
	1046.5022612023952,
	1108.7305239074892,
	1174.659071669631,
	1244.5079348883246,
	1318.5102276514808,
	1396.9129257320169,
	1479.977690846539,
	1567.9817439269987,
	1661.2187903197821,
	1760.000000000002,
	1864.6550460723618,
	1975.5332050244986,

	// O7
	2093.0045224047913,
	2217.4610478149793,
	2349.3181433392633,
	2489.0158697766506,
	2637.020455302963,
	2793.8258514640347,
	2959.9553816930793,
	3135.9634878539991,
	3322.437580639566,
	3520.0000000000055,
	3729.3100921447249,
	3951.0664100489994,
};

static uint64_t sample = 0;
static uint8_t volume_master;
static uint8_t volumes[NUM_NOTES];
static uint8_t notes[NUM_NOTES];
static uint8_t waves[NUM_NOTES];

void sound_set(uint32_t hz) {
	int divisor = 1193180 / hz;
	outportb(0x43, 0xb6);
	outportb(0x42, (uint8_t) (divisor));
	outportb(0x42, (uint8_t) (divisor >> 8));
}

void sound_on() {
	uint8_t res = inportb(0x61);
	if (res != (res | 3)) {
		outportb(0x61, res | 3);
	}
}

void sound_off() {
	uint8_t res = inportb(0x61) & 0xFC;
	outportb(0x61, res);
}

void beep() {
	sound_set(800);
	sound_on();
	timer_wait(20);
	sound_off();
}

void sound_note(uint8_t index, uint8_t octave, uint8_t note) {
	notes[index] = (octave << 4) | note;
}

void sound_volume(uint8_t index, uint8_t v) {
	volumes[index] = v;
}

void sound_master(uint8_t v) {
	volume_master = v;
}

void sound_wave(uint8_t index, uint8_t wave) {
	waves[index] = wave;
}

void sound_fill(int16_t *buf, size_t len) {
	for (size_t i = 0; i < len; i++) {
		double f = 0.0;

		for (size_t j = 0; j < NUM_NOTES; j++) {
			uint8_t octave = (notes[j] >> 4) & 0xF, note = notes[j] & 0xF;

			if (note == NOTE_NONE) {
				continue;
			}

			double note_freq = NOTES[octave * OCTAVE_SIZE + note], freq =
					note_freq / (double) SB16_SAMPLE_RATE, d = 0.0,
					offset = 0.0;

			switch (waves[j]) {
				case WAVE_SIN:
					d = sin(2.0 * M_PI * sample * freq);
					break;
				case WAVE_SQUARE:
					d = sin(2.0 * M_PI * sample * freq) >= 0.0 ? 1.0 : -1.0;
					break;
				case WAVE_TRIANGLE:
					d = fabs(fmod(4 * (sample * freq) + 1.0, 4.0) - 2.0) - 1;
					break;
				case WAVE_NOISE:
					offset = (freq * 128.0) * ((rand() / 4294967295.0) - 0.5);
					d = fabs(fmod(4 * (sample * freq + offset) + 1.0, 4.0) - 2.0)
							- 1;
					break;
			}

			d *= (volumes[j] / 255.0);
			f += d;
		}

		buf[i] = (int16_t) (((volume_master / 255.0) * 4096.0) * f);

		sample++;

		// avoid double overflow errors, instead just mess up one note every
		// few minutes
		sample %= (1 << 24);
	}
}

void init_sound() {
	memset(&notes, NOTE_NONE, sizeof(notes));
	memset(&waves, WAVE_SIN, sizeof(waves));
}

