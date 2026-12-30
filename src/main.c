#include <rp6502.h>
#include "xram.h"
#include <stdbool.h>
#include <stdlib.h>
#include "constants.h"
#include "input.h"
#include "player.h"
#include "clouds.h"
#include "landing.h"
#include "homebase.h"
#include "flags.h"
#include "enemybase.h"
#include "bullets.h"
#include "hostages.h"
#include "hud.h"
#include "explosion.h"
#include "smallexplosion.h"
#include "tanks.h"
#include "ebullets.h"
#include "bomb.h"
#include "balloon.h"
#include "jet.h"
#include "sound.h"
#include "music.h"
#include "highscore.h"
#include "menus.h"
#include "boom.h"


unsigned CHOPPER_CONFIG;            // Chopper Sprite Configuration
unsigned CHOPPER_LEFT_CONFIG;       // Chopper Left Sprite Configuration
unsigned CHOPPER_RIGHT_CONFIG;      // Chopper Right Sprite Configuration
unsigned GROUND_CONFIG;             // Ground Background Configuration
unsigned GROUND_MAP_START;          // Ground Background Configuration
unsigned GROUND_MAP_END;
unsigned CLOUD_A_CONFIG;            // Cloud A Sprite Configuration
unsigned CLOUD_B_CONFIG;            // Cloud B Sprite Configuration
unsigned CLOUD_C_CONFIG;            // Cloud C Sprite Configuration
unsigned LANDINGPAD_CONFIG;         // Landing Pad Sprite Configuration
unsigned HOMEBASE_CONFIG;           // Home Base Sprite Configuration
unsigned ENEMYBASE_CONFIG;          // Enemy Base Sprite Configuration
unsigned FLAGS_CONFIG;              // Flags Sprite Configuration
unsigned BULLET_CONFIG;             // Bullet Sprite Configuration
unsigned HOSTAGE_CONFIG;            // Hostage Sprite Configuration
unsigned TEXT_CONFIG;               // Text Plane Configuration
unsigned TEXT_PALETTE;              // Text Palette
unsigned text_message_addr;         // Text message address
unsigned LOGO_CONFIG;               // Logo Configuration (title screen)
unsigned LOGO_PALETTE;              // Logo Palette
unsigned EXPLOSION_LEFT_CONFIG;     // Explosion Sprite Configuration
unsigned EXPLOSION_RIGHT_CONFIG;    // Explosion Sprite Configuration
unsigned SMALL_EXPLOSION_CONFIG;    // Small Explosion Sprite Configuration
unsigned TANK_CONFIG;               // Tank Sprite Configuration
unsigned EBULLET_CONFIG;            // Enemy Bullet Sprite Configuration
unsigned BOOM_CONFIG;               // Boom Sprite Configuration
unsigned BALLOON_BOTTOM_CONFIG;     // Balloon Bottom Sprite Configuration
unsigned BALLOON_TOP_CONFIG;        // Balloon Top Sprite Configuration
unsigned JET_LEFT_CONFIG;           // Jet Left Sprite Configuration
unsigned JET_RIGHT_CONFIG;          // Jet Right Sprite Configuration
unsigned BOMB_CONFIG;               // Bomb Sprite Configuration
unsigned JET_BULLET_CONFIG;         // Jet Bullet Sprite Configuration
unsigned JET_BOMB_CONFIG;           // Jet Bomb Sprite Configuration
unsigned MINICHOPPER_CONFIG;        // Mini Chopper Sprite Configuration


static void init_graphics(void)
{
    // Initialize graphics here
    xregn(1, 0, 0, 1, 1); // 320x240 (4:3)

    uint16_t tile_palette[16] = {
        0x0020,  // Index 0 (Transparent)
        0x07E0,
        0xA8E6,
        0xEB2F,
        0xFFE0,
        0xFFFF,
        0xF4A7,
        0x4620,
        0x0020,
        0x0020,
        0x0020,
        0x0020,
        0x0020,
        0x0020,
        0x0020,
        0x0020,
    };

    RIA.addr0 = PALETTE_ADDR;
    RIA.step0 = 1;
    for (int i = 0; i < 16; i++) {
        // Write Low Byte, then High Byte
        RIA.rw0 = tile_palette[i] & 0xFF;
        RIA.rw0 = tile_palette[i] >> 8;
    }

    CHOPPER_CONFIG = SPRITE_DATA_END;
    CHOPPER_LEFT_CONFIG  = CHOPPER_CONFIG; // Chopper Left Sprite Configuration
    CHOPPER_RIGHT_CONFIG = CHOPPER_CONFIG + sizeof(mode4_sprite_t); // Chopper Right Sprite Configuration

    // Initialize chopper sprite configuration
    int16_t hardware_xl = chopper_xl >> SUBPIXEL_BITS;
    int16_t hardware_xr = chopper_xr >> SUBPIXEL_BITS;
    int16_t hardware_y = chopper_y >> SUBPIXEL_BITS;
    xram0_struct_set(CHOPPER_LEFT_CONFIG, mode4_sprite_t, x_pos_px, hardware_xl);
    xram0_struct_set(CHOPPER_LEFT_CONFIG, mode4_sprite_t, y_pos_px, hardware_y);
    xram0_struct_set(CHOPPER_LEFT_CONFIG, mode4_sprite_t, xram_sprite_ptr, get_chopper_sprite_ptr(0, 0));
    xram0_struct_set(CHOPPER_LEFT_CONFIG, mode4_sprite_t, log_size, 4);  // 16x16 sprite (2^4)
    xram0_struct_set(CHOPPER_LEFT_CONFIG, mode4_sprite_t, has_opacity_metadata, false);

    xram0_struct_set(CHOPPER_RIGHT_CONFIG, mode4_sprite_t, x_pos_px, hardware_xr);
    xram0_struct_set(CHOPPER_RIGHT_CONFIG, mode4_sprite_t, y_pos_px, hardware_y);
    xram0_struct_set(CHOPPER_RIGHT_CONFIG, mode4_sprite_t, xram_sprite_ptr, get_chopper_sprite_ptr(0, 1));
    xram0_struct_set(CHOPPER_RIGHT_CONFIG, mode4_sprite_t, log_size, 4);  // 16x16 sprite (2^4)
    xram0_struct_set(CHOPPER_RIGHT_CONFIG, mode4_sprite_t, has_opacity_metadata, false);


    // Add in HOSTAGES
    HOSTAGE_CONFIG = CHOPPER_RIGHT_CONFIG + sizeof(mode4_sprite_t);
    for (int i = 0; i < NUM_HOSTAGES; i++) {
        unsigned hostage_cfg = HOSTAGE_CONFIG + (i * sizeof(mode4_sprite_t));
        xram0_struct_set(hostage_cfg, mode4_sprite_t, x_pos_px, -16); // Off-screen initially
        xram0_struct_set(hostage_cfg, mode4_sprite_t, y_pos_px, -16);
        xram0_struct_set(hostage_cfg, mode4_sprite_t, xram_sprite_ptr, HOSTAGES_DATA); // Each hostage is 16x16 (512 bytes)
        xram0_struct_set(hostage_cfg, mode4_sprite_t, log_size, 4);  // 16x16 sprite (2^4)
        xram0_struct_set(hostage_cfg, mode4_sprite_t, has_opacity_metadata, false);
    }

    // Add in BULLET
    BULLET_CONFIG = HOSTAGE_CONFIG + (NUM_HOSTAGES * sizeof(mode4_sprite_t));
    xram0_struct_set(BULLET_CONFIG, mode4_sprite_t, x_pos_px, -8); // Off-screen initially
    xram0_struct_set(BULLET_CONFIG, mode4_sprite_t, y_pos_px, -8);
    xram0_struct_set(BULLET_CONFIG, mode4_sprite_t, xram_sprite_ptr, BULLET_DATA); // Bullet sprite data
    xram0_struct_set(BULLET_CONFIG, mode4_sprite_t, log_size, 1);  // 2x2 sprite (2^1)
    xram0_struct_set(BULLET_CONFIG, mode4_sprite_t, has_opacity_metadata, false);

    // Add in EXPLOSION
    EXPLOSION_LEFT_CONFIG = BULLET_CONFIG + sizeof(mode4_sprite_t);
    xram0_struct_set(EXPLOSION_LEFT_CONFIG, mode4_sprite_t, x_pos_px, -16); // Off-screen initially
    xram0_struct_set(EXPLOSION_LEFT_CONFIG, mode4_sprite_t, y_pos_px, -16);
    xram0_struct_set(EXPLOSION_LEFT_CONFIG, mode4_sprite_t, xram_sprite_ptr, EXPLOSION_DATA); // Explosion sprite data
    xram0_struct_set(EXPLOSION_LEFT_CONFIG, mode4_sprite_t, log_size, 4);  // 16x16 sprite (2^4)
    xram0_struct_set(EXPLOSION_LEFT_CONFIG, mode4_sprite_t, has_opacity_metadata, false);

    EXPLOSION_RIGHT_CONFIG = EXPLOSION_LEFT_CONFIG + sizeof(mode4_sprite_t);
    xram0_struct_set(EXPLOSION_RIGHT_CONFIG, mode4_sprite_t, x_pos_px, -16); // Off-screen initially
    xram0_struct_set(EXPLOSION_RIGHT_CONFIG, mode4_sprite_t, y_pos_px, -16);
    xram0_struct_set(EXPLOSION_RIGHT_CONFIG, mode4_sprite_t, xram_sprite_ptr, (EXPLOSION_DATA + 512)); // Explosion sprite data (right half)
    xram0_struct_set(EXPLOSION_RIGHT_CONFIG, mode4_sprite_t, log_size, 4);  // 16x16 sprite (2^4)
    xram0_struct_set(EXPLOSION_RIGHT_CONFIG, mode4_sprite_t, has_opacity_metadata, false);

    SMALL_EXPLOSION_CONFIG = EXPLOSION_RIGHT_CONFIG + sizeof(mode4_sprite_t);
    for (uint8_t i = 0; i < MAX_EXPLOSIONS; i++) {
        unsigned ptr = SMALL_EXPLOSION_CONFIG + i * sizeof(mode4_sprite_t);
        xram0_struct_set(ptr, mode4_sprite_t, x_pos_px, -8); // Off-screen initially
        xram0_struct_set(ptr, mode4_sprite_t, y_pos_px, -8);
        xram0_struct_set(ptr, mode4_sprite_t, xram_sprite_ptr, SMALL_EXPLOSION_DATA);
        xram0_struct_set(ptr, mode4_sprite_t, log_size, 3);  // 8x8 sprite (2^3)
        xram0_struct_set(ptr, mode4_sprite_t, has_opacity_metadata, false);
    }

    TANK_CONFIG = SMALL_EXPLOSION_CONFIG + (MAX_EXPLOSIONS * sizeof(mode4_sprite_t));
   
     // Configure all Tank Sprites
    int total_tank_sprites = NUM_TANKS * SPRITES_PER_TANK; // 18
    
    for (int i = 0; i < total_tank_sprites; i++) {
        unsigned cfg = TANK_CONFIG + (i * sizeof(mode4_sprite_t));
        
        xram0_struct_set(cfg, mode4_sprite_t, x_pos_px, -TANK_WIDTH_PX); // Off-screen initially
        xram0_struct_set(cfg, mode4_sprite_t, y_pos_px, -TANK_HEIGHT_PX);
        // Each tank sprite is 8x8 (128 bytes)
        xram0_struct_set(cfg, mode4_sprite_t, xram_sprite_ptr, (TANK_DATA + (i * 128)));
        xram0_struct_set(cfg, mode4_sprite_t, log_size, 3);  // 8x8 sprite (2^3)
        xram0_struct_set(cfg, mode4_sprite_t, has_opacity_metadata, false);
    }

    // Initialize Logical State
    for (int t = 0; t < NUM_TANKS; t++) {
        tanks[t].active = false;
        tanks[t].world_x = TANK_SPAWNS[t];
        tanks[t].y = GROUND_Y_SUB + (32 << SUBPIXEL_BITS); // Sit on ground
        tanks[t].direction = -1; // Move Left initially
        tanks[t].health = 3;
    }

    EBULLET_CONFIG = TANK_CONFIG + (total_tank_sprites * sizeof(mode4_sprite_t));

    for (int i = 0; i < NEBULLET; i++) {
        unsigned ebullet_cfg = EBULLET_CONFIG + (i * sizeof(mode4_sprite_t));
        xram0_struct_set(ebullet_cfg, mode4_sprite_t, x_pos_px, -8); // Off-screen initially
        xram0_struct_set(ebullet_cfg, mode4_sprite_t, y_pos_px, -8); 
        xram0_struct_set(ebullet_cfg, mode4_sprite_t, xram_sprite_ptr, BULLET_DATA); // Enemy Bullet sprite data -- same as player bullet
        xram0_struct_set(ebullet_cfg, mode4_sprite_t, log_size, 1);  // 2x2 sprite (2^1) 
        xram0_struct_set(ebullet_cfg, mode4_sprite_t, has_opacity_metadata, false);
    }

    BOOM_CONFIG = EBULLET_CONFIG + (NEBULLET * sizeof(mode4_sprite_t));
    xram0_struct_set(BOOM_CONFIG, mode4_sprite_t, x_pos_px, -16); // Off-screen initially
    xram0_struct_set(BOOM_CONFIG, mode4_sprite_t, y_pos_px, -16); 
    xram0_struct_set(BOOM_CONFIG, mode4_sprite_t, xram_sprite_ptr, BOOM_DATA); // Enemy Bullet sprite data -- same as player bullet
    xram0_struct_set(BOOM_CONFIG, mode4_sprite_t, log_size, 4);  // 16x16 sprite (2^4) 
    xram0_struct_set(BOOM_CONFIG, mode4_sprite_t, has_opacity_metadata, false);

    BALLOON_BOTTOM_CONFIG = BOOM_CONFIG + sizeof(mode4_sprite_t);
    xram0_struct_set(BALLOON_BOTTOM_CONFIG, mode4_sprite_t, x_pos_px, -16); // Off-screen initially
    xram0_struct_set(BALLOON_BOTTOM_CONFIG, mode4_sprite_t, y_pos_px, -16); 
    xram0_struct_set(BALLOON_BOTTOM_CONFIG, mode4_sprite_t, xram_sprite_ptr, BALLOON_DATA); // Balloon sprite data
    xram0_struct_set(BALLOON_BOTTOM_CONFIG, mode4_sprite_t, log_size, 4);  // 16x16 sprite (2^4) 
    xram0_struct_set(BALLOON_BOTTOM_CONFIG, mode4_sprite_t, has_opacity_metadata, false);

    BALLOON_TOP_CONFIG = BALLOON_BOTTOM_CONFIG + sizeof(mode4_sprite_t);
    xram0_struct_set(BALLOON_TOP_CONFIG, mode4_sprite_t, x_pos_px, -16); // Off-screen initially
    xram0_struct_set(BALLOON_TOP_CONFIG, mode4_sprite_t, y_pos_px, -16); 
    xram0_struct_set(BALLOON_TOP_CONFIG, mode4_sprite_t, xram_sprite_ptr, (BALLOON_DATA + 1024)); // Balloon sprite data
    xram0_struct_set(BALLOON_TOP_CONFIG, mode4_sprite_t, log_size, 4);  // 16x16 sprite (2^4) 
    xram0_struct_set(BALLOON_TOP_CONFIG, mode4_sprite_t, has_opacity_metadata, false);

    JET_LEFT_CONFIG = BALLOON_TOP_CONFIG + sizeof(mode4_sprite_t);
    xram0_struct_set(JET_LEFT_CONFIG, mode4_sprite_t, x_pos_px, -16); // Off-screen initially
    xram0_struct_set(JET_LEFT_CONFIG, mode4_sprite_t, y_pos_px, -16); 
    xram0_struct_set(JET_LEFT_CONFIG, mode4_sprite_t, xram_sprite_ptr, JET_DATA); // Jet sprite data
    xram0_struct_set(JET_LEFT_CONFIG, mode4_sprite_t, log_size, 3);  // 8x8 sprite (2^3) 
    xram0_struct_set(JET_LEFT_CONFIG, mode4_sprite_t, has_opacity_metadata, false);

    JET_RIGHT_CONFIG = JET_LEFT_CONFIG + sizeof(mode4_sprite_t);
    xram0_struct_set(JET_RIGHT_CONFIG, mode4_sprite_t, x_pos_px, -16); // Off-screen initially
    xram0_struct_set(JET_RIGHT_CONFIG, mode4_sprite_t, y_pos_px, -16); 
    xram0_struct_set(JET_RIGHT_CONFIG, mode4_sprite_t, xram_sprite_ptr, (JET_DATA + 128)); // Jet sprite data
    xram0_struct_set(JET_RIGHT_CONFIG, mode4_sprite_t, log_size, 3);  // 8x8 sprite (2^3) 
    xram0_struct_set(JET_RIGHT_CONFIG, mode4_sprite_t, has_opacity_metadata, false);

    BOMB_CONFIG = JET_RIGHT_CONFIG + sizeof(mode4_sprite_t);
    xram0_struct_set(BOMB_CONFIG, mode4_sprite_t, x_pos_px, -16); // Off-screen initially
    xram0_struct_set(BOMB_CONFIG, mode4_sprite_t, y_pos_px, -16); 
    xram0_struct_set(BOMB_CONFIG, mode4_sprite_t, xram_sprite_ptr, BOMB_DATA); // Bomb sprite data
    xram0_struct_set(BOMB_CONFIG, mode4_sprite_t, log_size, 3);  // 8x8 sprite (2^3) 
    xram0_struct_set(BOMB_CONFIG, mode4_sprite_t, has_opacity_metadata, false);

    JET_BULLET_CONFIG = BOMB_CONFIG + sizeof(mode4_sprite_t);
    xram0_struct_set(JET_BULLET_CONFIG, mode4_sprite_t, x_pos_px, -16); // Off-screen initially
    xram0_struct_set(JET_BULLET_CONFIG, mode4_sprite_t, y_pos_px, -16);
    xram0_struct_set(JET_BULLET_CONFIG, mode4_sprite_t, xram_sprite_ptr, BULLET_DATA); // Jet Bullet sprite data
    xram0_struct_set(JET_BULLET_CONFIG, mode4_sprite_t, log_size, 1);  // 4x4 sprite (2^1)
    xram0_struct_set(JET_BULLET_CONFIG, mode4_sprite_t, has_opacity_metadata, false);

    JET_BOMB_CONFIG = JET_BULLET_CONFIG + sizeof(mode4_sprite_t);
    xram0_struct_set(JET_BOMB_CONFIG, mode4_sprite_t, x_pos_px, -16); // Off-screen initially
    xram0_struct_set(JET_BOMB_CONFIG, mode4_sprite_t, y_pos_px, -16);
    xram0_struct_set(JET_BOMB_CONFIG, mode4_sprite_t, xram_sprite_ptr, BOMB_DATA); // Jet Bomb sprite data
    xram0_struct_set(JET_BOMB_CONFIG, mode4_sprite_t, log_size, 3);  // 8x8 sprite (2^2)
    xram0_struct_set(JET_BOMB_CONFIG, mode4_sprite_t, has_opacity_metadata, false);

    MINICHOPPER_CONFIG = JET_BOMB_CONFIG + sizeof(mode4_sprite_t);
    for (int i = 0; i < LIVES_STARTING; i++) {
        unsigned minichopper_cfg = MINICHOPPER_CONFIG + (i * sizeof(mode4_sprite_t));
        xram0_struct_set(minichopper_cfg, mode4_sprite_t, x_pos_px, -16); // Off-screen initially
        xram0_struct_set(minichopper_cfg, mode4_sprite_t, y_pos_px, -16);
        xram0_struct_set(minichopper_cfg, mode4_sprite_t, xram_sprite_ptr, MINICHOPPER_DATA); // Mini Chopper sprite data
        xram0_struct_set(minichopper_cfg, mode4_sprite_t, log_size, 3);  // 8x8 sprite (2^3)
        xram0_struct_set(minichopper_cfg, mode4_sprite_t, has_opacity_metadata, false);
    }

    // The planes: 0 has the ground and the buildings and clouds, 1 what flies and drives, and 2 the text, over all of it.
    xregn(1, 0, 1, 5, 4, 0, CHOPPER_LEFT_CONFIG, 2 + NUM_HOSTAGES + NUM_BULLETS + 2 + MAX_EXPLOSIONS + total_tank_sprites + NEBULLET + 8, 1); // Enable sprites
    // The small choppers are over the text, at the top
    xregn(1, 0, 1, 7, 4, 0, MINICHOPPER_CONFIG, LIVES_STARTING, 2, 0, 16);

    unsigned FOREGROUND_SPRITE_END = MINICHOPPER_CONFIG + (LIVES_STARTING * sizeof(mode4_sprite_t));


    // -----------------------------------------------------
    // SETUP CLOUDS
    // -----------------------------------------------------

    for (int i = 0; i < NUM_CLOUDS; i++) {
        // Random depth shift: 1 (fast), 2 (medium), or 3 (slow)
        cloud_depth_shift[i] = i + 1;
        
        // Random Height
        // cloud_y[i] = (rand() % (MAX_CLOUD_Y - MIN_CLOUD_Y)) + MIN_CLOUD_Y;
        int32_t screen_pos = ((i * 60) << SUBPIXEL_BITS) + MIN_CLOUD_Y; // Spread screen positions
        cloud_y[i] = screen_pos;

        // Spread out World X initially (0, 320, 640 approx)
        // screen_pos = (i * 120) << SUBPIXEL_BITS; // Spread screen positions
        screen_pos = (rand() % SCREEN_WIDTH) << SUBPIXEL_BITS;
        cloud_world_x[i] = screen_pos;       // Simple init since camera is 0
    }

    CLOUD_A_CONFIG = FOREGROUND_SPRITE_END;
    CLOUD_B_CONFIG = CLOUD_A_CONFIG + sizeof(mode4_sprite_t);
    CLOUD_C_CONFIG = CLOUD_B_CONFIG + sizeof(mode4_sprite_t);

    xram0_struct_set(CLOUD_A_CONFIG, mode4_sprite_t, x_pos_px, cloud_world_x[0] >> SUBPIXEL_BITS);
    xram0_struct_set(CLOUD_A_CONFIG, mode4_sprite_t, y_pos_px, cloud_y[0] >> SUBPIXEL_BITS);
    xram0_struct_set(CLOUD_A_CONFIG, mode4_sprite_t, xram_sprite_ptr, CLOUD_A_DATA);
    xram0_struct_set(CLOUD_A_CONFIG, mode4_sprite_t, log_size, 5);  // 32x32 sprite (2^5)
    xram0_struct_set(CLOUD_A_CONFIG, mode4_sprite_t, has_opacity_metadata, false);

    xram0_struct_set(CLOUD_B_CONFIG, mode4_sprite_t, x_pos_px, cloud_world_x[1] >> SUBPIXEL_BITS);
    xram0_struct_set(CLOUD_B_CONFIG, mode4_sprite_t, y_pos_px, cloud_y[1] >> SUBPIXEL_BITS);
    xram0_struct_set(CLOUD_B_CONFIG, mode4_sprite_t, xram_sprite_ptr, CLOUD_B_DATA);
    xram0_struct_set(CLOUD_B_CONFIG, mode4_sprite_t, log_size, 5);  // 32x32 sprite (2^5)
    xram0_struct_set(CLOUD_B_CONFIG, mode4_sprite_t, has_opacity_metadata, false);

    xram0_struct_set(CLOUD_C_CONFIG, mode4_sprite_t, x_pos_px, cloud_world_x[2] >> SUBPIXEL_BITS);
    xram0_struct_set(CLOUD_C_CONFIG, mode4_sprite_t, y_pos_px, cloud_y[2] >> SUBPIXEL_BITS);
    xram0_struct_set(CLOUD_C_CONFIG, mode4_sprite_t, xram_sprite_ptr, CLOUD_C_DATA);
    xram0_struct_set(CLOUD_C_CONFIG, mode4_sprite_t, log_size, 4);  // 16x16 sprite (2^4)
    xram0_struct_set(CLOUD_C_CONFIG, mode4_sprite_t, has_opacity_metadata, false);

    // SETUP LANDING PAD SPRITE

    LANDINGPAD_CONFIG = CLOUD_C_CONFIG + sizeof(mode4_sprite_t);
    for (int i = 0; i < NUM_LANDING_PAD_SPRITE; i++) {
        unsigned landing_pad_cfg = LANDINGPAD_CONFIG + (i * sizeof(mode4_sprite_t));
        unsigned data_ptr = LANDINGPAD_DATA + (i * 512); // Each landing pad is 16x16 (512 bytes)
        xram0_struct_set(landing_pad_cfg, mode4_sprite_t, x_pos_px, -16); // Off-screen initially
        xram0_struct_set(landing_pad_cfg, mode4_sprite_t, y_pos_px, -16);
        xram0_struct_set(landing_pad_cfg, mode4_sprite_t, xram_sprite_ptr, data_ptr); // Each landing pad is 16x16 (512 bytes)
        xram0_struct_set(landing_pad_cfg, mode4_sprite_t, log_size, 4);  // 16x16 sprite (2^4)
        xram0_struct_set(landing_pad_cfg, mode4_sprite_t, has_opacity_metadata, false);
    }

    // SETUP HOMEBASE SPRITE

    HOMEBASE_CONFIG = LANDINGPAD_CONFIG + (NUM_LANDING_PAD_SPRITE * sizeof(mode4_sprite_t));
    for (int i = 0; i < NUM_HOMEBASE_SPRITE; i++) {
        unsigned homebase_cfg = HOMEBASE_CONFIG + (i * sizeof(mode4_sprite_t));
        unsigned data_ptr = HOMEBASE_DATA + (i * 512); // Each home base is 16x16 (512 bytes)
        xram0_struct_set(homebase_cfg, mode4_sprite_t, x_pos_px, -16); // Off-screen initially
        xram0_struct_set(homebase_cfg, mode4_sprite_t, y_pos_px, -16);
        xram0_struct_set(homebase_cfg, mode4_sprite_t, xram_sprite_ptr, data_ptr); // Each home base is 16x16 (512 bytes)
        xram0_struct_set(homebase_cfg, mode4_sprite_t, log_size, 4);  // 16x16 sprite (2^4)
        xram0_struct_set(homebase_cfg, mode4_sprite_t, has_opacity_metadata, false);
    }

    // SET UP ENEMY BASE SPRITE

    ENEMYBASE_CONFIG = HOMEBASE_CONFIG + (NUM_HOMEBASE_SPRITE * sizeof(mode4_sprite_t));
    for (int i = 0; i < NUM_ENEMYBASE_SPRITE; i++) {
        unsigned enemybase_cfg = ENEMYBASE_CONFIG + (i * sizeof(mode4_sprite_t));
        unsigned data_ptr = ENEMYBASE_DATA + (i * 2048); // Each enemy base is 32x32 (2048 bytes)
        xram0_struct_set(enemybase_cfg, mode4_sprite_t, x_pos_px, -32); // Off-screen initially
        xram0_struct_set(enemybase_cfg, mode4_sprite_t, y_pos_px, -32);
        xram0_struct_set(enemybase_cfg, mode4_sprite_t, xram_sprite_ptr, data_ptr); // Each enemy base is 32x32 (2048 bytes)
        xram0_struct_set(enemybase_cfg, mode4_sprite_t, log_size, 5);  // 32x32 sprite (2^5)
        xram0_struct_set(enemybase_cfg, mode4_sprite_t, has_opacity_metadata, false);
    }

    // SET UP FLAG SPRITE
    FLAGS_CONFIG = ENEMYBASE_CONFIG + (NUM_ENEMYBASE_SPRITE * sizeof(mode4_sprite_t));
    xram0_struct_set(FLAGS_CONFIG, mode4_sprite_t, x_pos_px, -16); // Off-screen initially
    xram0_struct_set(FLAGS_CONFIG, mode4_sprite_t, y_pos_px, -16);
    xram0_struct_set(FLAGS_CONFIG, mode4_sprite_t, xram_sprite_ptr, FLAGS_DATA);
    xram0_struct_set(FLAGS_CONFIG, mode4_sprite_t, log_size, 4);  // 16x16 sprite (2^4)
    xram0_struct_set(FLAGS_CONFIG, mode4_sprite_t, has_opacity_metadata, false);

    xregn(1, 0, 1, 5, 4, 0, CLOUD_A_CONFIG, NUM_CLOUDS + NUM_LANDING_PAD_SPRITE + NUM_HOMEBASE_SPRITE + NUM_ENEMYBASE_SPRITE + NUM_FLAGS, 0); // Enable sprite

    unsigned END_OF_SPRITES = FLAGS_CONFIG + (NUM_FLAGS * sizeof(mode4_sprite_t));

    // Sky Map
    GROUND_MAP_START = END_OF_SPRITES; // Sky Background Configuration
    GROUND_MAP_END   = (GROUND_MAP_START + GROUND_MAP_SIZE);

    // -----------------------------------------------------
    // 3. FILL GROUND MAP (Plane 2 - Data)
    // -----------------------------------------------------

    RIA.addr0 = GROUND_MAP_START;

    RIA.step0 = 1;

    for (int y = 0; y < 15; y++) {
        for (int x = 0; x < 20; x++) {
            uint8_t tile_id = 0; // Default Transparent (if Color 0 is alpha)

            // Ground Logic
            if (y >= 12) {
                tile_id = 1; // Solid Ground
            }
            else if (y == 11) {
                // Mountain Range (2-9)
                tile_id = 2 + (x % 8);
            }
            
            RIA.rw0 = tile_id;
        }
    }

    GROUND_CONFIG = GROUND_MAP_END;

    // // -----------------------------------------------------
    // // 2. CONFIGURE PLANE 2 (The Background)
    // // -----------------------------------------------------
    // // We write to the address GROUND_CONFIG


    xram0_struct_set(GROUND_CONFIG, mode2_config_t, x_wrap, true);
    xram0_struct_set(GROUND_CONFIG, mode2_config_t, y_wrap, true);
    xram0_struct_set(GROUND_CONFIG, mode2_config_t, x_pos_px, 0);
    xram0_struct_set(GROUND_CONFIG, mode2_config_t, y_pos_px, 0);
    xram0_struct_set(GROUND_CONFIG, mode2_config_t, width_tiles, 20);
    xram0_struct_set(GROUND_CONFIG, mode2_config_t, height_tiles, 15);
    xram0_struct_set(GROUND_CONFIG, mode2_config_t, xram_data_ptr, GROUND_MAP_START);
    xram0_struct_set(GROUND_CONFIG, mode2_config_t, xram_palette_ptr, PALETTE_ADDR);
    xram0_struct_set(GROUND_CONFIG, mode2_config_t, xram_tile_ptr, GROUND_DATA);


    // Enable Plane 2 (Background) at Register 9
    // Args: dev(1), chan(0), reg(9), count(3), mode(2), options(0), config_addr
    xregn(1, 0, 1, 4, 2, 10, GROUND_CONFIG, 0); // Enable sprite

    TEXT_CONFIG = GROUND_CONFIG + sizeof(mode2_config_t);
    TEXT_PALETTE = TEXT_CONFIG + sizeof(mode1_config_t);
    LOGO_CONFIG = TEXT_PALETTE + 32;
    LOGO_PALETTE = LOGO_CONFIG + sizeof(mode3_config_t);
    text_message_addr = LOGO_PALETTE + 32; // It ends at 0xFD2A, and PALETTE_ADDR is next

    xram0_struct_set(TEXT_CONFIG, mode1_config_t, x_wrap, 0);
    xram0_struct_set(TEXT_CONFIG, mode1_config_t, y_wrap, 0);
    xram0_struct_set(TEXT_CONFIG, mode1_config_t, x_pos_px, 0);
    xram0_struct_set(TEXT_CONFIG, mode1_config_t, y_pos_px, 0);
    xram0_struct_set(TEXT_CONFIG, mode1_config_t, width_chars, TEXT_COLS);
    xram0_struct_set(TEXT_CONFIG, mode1_config_t, height_chars, TEXT_ROWS);
    xram0_struct_set(TEXT_CONFIG, mode1_config_t, xram_data_ptr, text_message_addr);
    xram0_struct_set(TEXT_CONFIG, mode1_config_t, xram_palette_ptr, TEXT_PALETTE);
    xram0_struct_set(TEXT_CONFIG, mode1_config_t, xram_font_ptr, 0xFFFF);
    init_hud();
    clear_text_screen();

    // Mode 1, 4-bit colour and 8x8 letters, config, plane, first and last line
    xregn(1, 0, 1, 6, 1, 2, TEXT_CONFIG, 2, 0, TEXT_ROWS * 8);
}

void init_game_logic(void) {
    hostages_on_board = 0;
    hostages_rescued_count = 0;
    hostages_lost_count = 0;
    hostages_total_spawned = 0;
    dropoff_timer = 0;

    // 2. Reset Hostages & Clear Sprites
    for (int i = 0; i < NUM_HOSTAGES; i++) {
        // Reset Logic
        hostages[i].state = H_STATE_INACTIVE;
        hostages[i].world_x = 0; 
        hostages[i].y = GROUND_Y_SUB - (16 << SUBPIXEL_BITS);
        
        // --- FIX: CLEAR HARDWARE SPRITES ---
        // Move them off-screen immediately so they don't linger
        unsigned cfg = HOSTAGE_CONFIG + (i * sizeof(mode4_sprite_t));
        xram0_struct_set(cfg, mode4_sprite_t, x_pos_px, -32);
        xram0_struct_set(cfg, mode4_sprite_t, y_pos_px, -32);
    }

    // 3. Reset Bases
    for (int i = 0; i < NUM_ENEMY_BASES; i++) {
        base_state[i].destroyed = false;
        base_state[i].hostages_remaining = HOSTAGES_PER_BASE;
        base_state[i].spawn_timer = 0;
        
        // Reset Tank Inventory (if tracked here)
        // Note: Actual tank activation logic handles the rest
        base_state[i].tanks_remaining = 0; 
        base_state[i].tank_cooldown = 0;
    }

    // Reset Active Tank Pool
    for (int t = 0; t < NUM_TANKS; t++) {
        tanks[t].active = false;
    }

    // 4. Everything that flies, and what's left of it
    reset_boom();
    reset_tanks();
    reset_tank_bullets();
    reset_jet();
    reset_balloon();
    bullet_active = false;
    bomb_active = false;
    xram0_struct_set(BULLET_CONFIG, mode4_sprite_t, y_pos_px, -32);
    xram0_struct_set(BOMB_CONFIG, mode4_sprite_t, y_pos_px, -32);
    reset_explosion();
    reset_small_explosions();
}

typedef enum {
    STATE_TITLE,
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_GAME_OVER
} GameState;

GameState game_state = STATE_TITLE;
int lives = LIVES_STARTING;

static bool sortie_msg_active = false;
static uint8_t sortie_timer = 0;

static void trigger_sortie_display(void) {
    draw_sortie_message(lives);
    sortie_msg_active = true;
    sortie_timer = 120; // 2 seconds of flight time before fading
}

// Demo Mode Variables
bool is_demo_mode = false;
static uint16_t input_idle_timer = 0;
#define DEMO_START_DELAY 1800 // 30 Seconds (60fps)
#define DEMO_LENGTH      1800

// Title Screen indicator
bool is_title_screen = false;

uint8_t anim_timer = 0;

// Every change of state goes through one of these. swallow_buttons(): what's held now counts only after it's been let go.

static void enter_title(void) {
    game_state = STATE_TITLE;
    is_title_screen = true;
    is_demo_mode = false;
    input_idle_timer = 0;
    swallow_buttons();

    stop_chopper_sound();
    hide_hud();
    init_game_logic();
    respawn_player();
    show_title();
    start_title_music();
}

static void enter_mission(bool demo) {
    game_state = STATE_PLAYING;
    is_title_screen = false;
    is_demo_mode = demo;
    input_idle_timer = 0;
    swallow_buttons();

    stop_music();
    hide_title();
    init_game_logic();
    lives = LIVES_STARTING;
    respawn_player();
    show_hud();
    if (demo) {
        sortie_msg_active = false;
        show_message("DEMO - PRESS A BUTTON", COL_CYAN);
    } else {
        trigger_sortie_display();
    }
}

static void enter_pause(void) {
    game_state = STATE_PAUSED;
    swallow_buttons();
    stop_chopper_sound();
    show_pause();
}

static void resume(void) {
    game_state = STATE_PLAYING;
    swallow_buttons();
    hide_pause();
}

static void enter_game_over(const char *heading, uint8_t color) {
    game_state = STATE_GAME_OVER;
    sortie_msg_active = false;
    swallow_buttons();
    stop_chopper_sound();
    update_hud();
    show_results(heading, color);
    start_end_music();
}

// Back to whatever started the game: the Picocomputer's monitor, or a launcher
static void quit(void) {
    stop_all_sound();
    exit(0);
}

static void play_frame(void) {
    // In the demo any button goes back to the title, and so does the end of it
    if (is_demo_mode && (is_any_input_pressed() || (pressed & PRESS_ESC) || ++input_idle_timer > DEMO_LENGTH)) {
        enter_title();
        return;
    }
    if (!is_demo_mode && (pressed & (PRESS_PAUSE | PRESS_ESC))) {
        enter_pause();
        return;
    }

    // Update animation frames
    anim_timer++;

    update_chopper_state();
    update_clouds();
    update_landing();
    update_homebase();
    update_flags();
    update_enemybase();
    update_balloon();
    update_boom();
    update_bullet();
    check_bullet_collisions();
    update_tank_bullets();
    update_bomb();
    update_hostages();
    update_explosion();
    update_small_explosions();
    update_tanks();
    update_jet();
    update_hud();

    // --- SORTIE MESSAGE LOGIC ---
    // Only count down if player has TAKEN OFF (is in the air)
    if (sortie_msg_active && chopper_y < GROUND_Y_SUB && --sortie_timer == 0) {
        clear_message();
        sortie_msg_active = false;
    }

    // --- END GAME CONDITIONS ---
    if (player_state == PLAYER_WAITING_FOR_RESPAWN) {
        if (is_demo_mode) {
            respawn_player(); // As often as it takes
        } else if (--lives > 0) {
            respawn_player();
            trigger_sortie_display();
        } else {
            enter_game_over("GAME OVER", COL_RED);
            return;
        }
    }

    // Every hostage is accounted for (either dead or safe). More saved than lost: it's a win!
    if ((hostages_rescued_count + hostages_lost_count) >= TOTAL_HOSTAGES) {
        if (hostages_rescued_count > hostages_lost_count) enter_game_over("MISSION COMPLETE", COL_GREEN);
        else enter_game_over("MISSION FAILED", COL_RED);
    }
}

static void title_frame(void) {
    update_chopper_state();
    update_music();
    update_clouds();
    update_landing();
    update_homebase();
    update_flags();
    update_enemybase();

    switch (title_menu()) {
        case MENU_START: enter_mission(false); return;
        case MENU_QUIT: quit(); return;
        default: break;
    }

    if (is_any_input_pressed() || pressed) input_idle_timer = 0;
    else if (++input_idle_timer > DEMO_START_DELAY) enter_mission(true);
}

static void pause_frame(void) {
    switch (pause_menu()) {
        case MENU_RESUME: resume(); break;
        case MENU_END_MISSION: enter_title(); break;
        case MENU_QUIT: quit(); break;
        default: break;
    }
}

int main(void)
{
    load_high_scores(); // Load high scores from disk

    // Enable keyboard input
    xregn(0, 0, 0, 1, KEYBOARD_INPUT);
    // Enable gamepad input
    xregn(0, 0, 2, 1, GAMEPAD_INPUT);

    init_graphics();
    init_input_system(); // Initialize input mappings (ensure `button_mappings` are set)
    init_psg(); // Initialize PSG sound system
    init_music(); // Initialize music system
    enter_title();

    uint8_t vsync_last = RIA.vsync;

    while (1)
    {
        if (RIA.vsync == vsync_last)
            continue;
        vsync_last = RIA.vsync;

        handle_input();

        switch (game_state) {
            case STATE_TITLE:
                title_frame();
                break;
            case STATE_PLAYING:
                play_frame();
                break;
            case STATE_PAUSED:
                pause_frame();
                break;
            case STATE_GAME_OVER:
                update_music();
                if (results_menu() == MENU_DONE) enter_title();
                break;
        }

        // ALT+F4 exits from anywhere
        if ((key(KEY_LEFTALT) || key(KEY_RIGHTALT)) && key(KEY_F4))
            quit();
    }
}
