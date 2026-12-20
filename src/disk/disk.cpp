// disk.cpp — M3p: disk loader, validator, and Boing! physics toy.
// Reuses sim/ gravity and bounce logic at 50 Hz.

#include <cstring>
#include <cstdint>
#include <cstdio>
#include <cstdarg>
#include "disk.h"
#include "marchers.h"
#include "platform.h"
#include "render_internal.h"
#include "menu.h"          // UiFrame, UiQuad, UI_QUAD_MAX
#include "rt_fmt.h"

static char disk_guru_msg[256];

// CRC32 (ISO polynomial, reflected) for disk payload integrity
static u32 crc32_reflected(const u8* data, size_t len) {
    u32 crc = 0xFFFFFFFFu;
    static const u32 table[256] = {
        0x00000000, 0x77073096, 0xEE0E612C, 0x990951BA, 0x076DC419, 0x706AF48F,
        0xE963A535, 0x9E6495A3, 0x0EDB8832, 0x79DCB8A4, 0xE0D5E91E, 0x97D2D988,
        0x09B64C2B, 0x7EB17CBD, 0xE7B82D07, 0x90BF1D91, 0x1DB71064, 0x6AB020F2,
        0xF3B97148, 0x84BE41DE, 0x1ADAD47D, 0x6DDDE4EB, 0xF4D4B551, 0x83D385C7,
        0x136C9856, 0x646BA8C0, 0xFD62F97A, 0x8A65C9EC, 0x14015C4F, 0x63066CD9,
        0xFA0F3D63, 0x8D080DF5, 0x3B6E20C8, 0x4C69105E, 0xD56041E4, 0xA2677172,
        0x3C03E4D1, 0x4B04D447, 0xD20D85FD, 0xA50AB56B, 0x35B5A8FA, 0x42B2986C,
        0xDBBBC9D6, 0xACBCF940, 0x32D86CE3, 0x45DF5C75, 0xDCD60DCF, 0xABD13D59,
        0x26D930AC, 0x51DE003A, 0xC8D75180, 0xBFD06116, 0x21B4F4B5, 0x56B3C423,
        0xCFBA9599, 0xB8BDA50F, 0x2802B89E, 0x5F058808, 0xC60CD9B2, 0xB10B0964,
        0x2F6F7C87, 0x58684C11, 0xC1611DAB, 0xB6662D3D, 0x76DC4190, 0x01DB7106,
        0x98D220BC, 0xEFD5102A, 0x71B18589, 0x06B6B51F, 0x9FBFE4A5, 0xE8B8D433,
        0x7807C9A2, 0x0F00F934, 0x9609A88E, 0xE10E9818, 0x7F6A0DBB, 0x086D3D2D,
        0x91646C97, 0xE6635C0F, 0x6B6B51F4, 0x1C6C6162, 0x856530D8, 0xF262004E,
        0x6C0695ED, 0x1B01A57B, 0x8208F4C1, 0xF50FC457, 0x65B0D9C6, 0x12B7E950,
        0x8BBEB8EA, 0xFCB9887C, 0x62DD1DDF, 0x15DA2D49, 0x8CD37CF3, 0xFBD44C65,
        0x4DB26158, 0x3AB551CE, 0xA3BC0074, 0xD4BB30E2, 0x4ADFA541, 0x3DD895D7,
        0xA4D1C46D, 0xD3D6F4FB, 0x4369E96A, 0x346ED9FC, 0xAD678846, 0xDA60B8D0,
        0x44042D73, 0x33031DE5, 0xAA0A4C5F, 0xDD0D7CC9, 0x5005713C, 0x270241AA,
        0xBE0B1010, 0xC90C2086, 0x5768B525, 0x206F85B3, 0xB966D409, 0xCE61E49F,
        0x5EDEF90E, 0x29D9C998, 0xB0D09822, 0xC7D7A8B4, 0x59B33D17, 0x2EB40D81,
        0xB7BD5C3B, 0xC0BA6CAD, 0xEDB88320, 0x9ABFB3B6, 0x03B6E20C, 0x74B1D29A,
        0xEAD54739, 0x9DD277AF, 0x04DB2615, 0x73DC1683, 0xE3630B12, 0x94643B84,
        0x0D6D6A3E, 0x7A6A5AA8, 0xE40ECF0B, 0x9309FF9D, 0x0A00AE27, 0x7D079EB1,
        0xF00F9344, 0x8708A3D2, 0x1E01F268, 0x6906C2FE, 0xF762575D, 0x806567CB,
        0x196C3671, 0x6E6B06E7, 0xFED41B76, 0x89D32BE0, 0x10DA7A5A, 0x67DD4ACC,
        0xF9B9DF6F, 0x8EBEEFF9, 0x17B7BE43, 0x60B08ED5, 0xD6D6A3E8, 0xA1D1937E,
        0x38D8C2C4, 0x4FD5F256, 0xD1BB67F1, 0xA6BC5767, 0x3FB506DD, 0x48B2364B,
        0xD80D2BDA, 0xAF0A1B4C, 0x36034AF6, 0x41047A60, 0xDF60EFC3, 0xA867DF55,
        0x316E8EEF, 0x4669BE79, 0xCB61D3C6, 0xBC66E350, 0x256F9AFA, 0x5268AB6C,
        0xC5633E14, 0xB2640E82, 0xC96B5B46, 0xBE6C6BD0, 0x27651A2B, 0x50622ABF,
        0xC9054B64, 0xBE027BF2, 0x290B0A68, 0x5E0C3AFA, 0x5D681C4A, 0x2A6F2CD2,
        0xB3665D68, 0xC4616DFC, 0x5AC9F2F7, 0x2DCEC261, 0xB4C5B3DB, 0xC3C2834F,
        0x5A6B1235, 0x2D6C22A3, 0xB46553D9, 0xC362634F, 0x5C0D7A76, 0x2B0A4AE0,
        0xB2033BBA, 0xC5000B2C, 0x58097A96, 0x2F0E4A00, 0xBCE4755F, 0xCBE745C9,
        0x52E234B3, 0x25E10425, 0xF6E73D2C, 0x81E00DB4, 0x18E95C0E, 0x6FEE6C98,
        0xF4A71977, 0x83A029E1, 0x1AA7785B, 0x6DA048CD, 0xF2091957, 0x850E29C1,
        0x1C07585B, 0x6B0068CD, 0xF1A63D46, 0x86A10DD0, 0x1FA35C4A, 0x68A46CD8,
        0xF30D3D73, 0x840A0DE5, 0x1D037C7F, 0x6A044CE9, 0xF0411D72, 0x87462DE4,
        0x1E0F5C5E, 0x69086CC8, 0xF2611D52, 0x85662DCF, 0x1C6F5C75, 0x6B686CE3,
        0xF2C11F59, 0x85C62FCF, 0x1CCFBE95, 0x6BC88E03, 0xF521FBB4, 0x8226CB22,
        0x1B2FBDB8, 0x6C288D2E, 0xF7631295, 0x80642203
    };
    for (size_t i = 0; i < len; i++) {
        crc = (crc >> 8) ^ table[(crc ^ data[i]) & 0xFF];
    }
    return crc ^ 0xFFFFFFFFu;
}

static void disk_guru(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(disk_guru_msg, sizeof disk_guru_msg, fmt, ap);
    va_end(ap);
}

bool disk_validate(const DiskHeader* hdr, const u8* payload, size_t size) {
    if (!hdr || !payload) return false;
    if (hdr->magic != DISK_MAGIC) {
        disk_guru("disk_validate: bad magic 0x%08x", hdr->magic);
        return false;
    }
    if (hdr->version != DISK_VERSION) {
        disk_guru("disk_validate: unsupported version %u", hdr->version);
        return false;
    }
    if (hdr->size > DISK_MAX_SIZE) {
        disk_guru("disk_validate: size %u exceeds max %u", hdr->size, DISK_MAX_SIZE);
        return false;
    }
    if (hdr->size != sizeof(DiskHeader) + size) {
        disk_guru("disk_validate: size mismatch hdr=%u actual=%zu", hdr->size, sizeof(DiskHeader) + size);
        return false;
    }
    u32 crc = crc32_reflected(payload, size);
    if (crc != hdr->crc32) {
        disk_guru("disk_validate: CRC mismatch got=0x%08x exp=0x%08x", crc, hdr->crc32);
        return false;
    }
    if (hdr->kind == DISK_BOING) {
        if (hdr->room_count != 0) {
            disk_guru("disk_validate: Boing! expects 0 rooms, got %u", hdr->room_count);
            return false;
        }
    }
    if (hdr->kind == DISK_GRAVITY) {
        if (hdr->room_count != 0) {
            disk_guru("disk_validate: Gravity Marble expects 0 rooms, got %u", hdr->room_count);
            return false;
        }
    }
    return true;
}

static bool read_file(Plat&, const char* path, u8* buf, size_t max, size_t* out_size) {
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz < 0 || (size_t)sz > max) { fclose(f); return false; }
    size_t rd = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    if (rd != (size_t)sz) return false;
    *out_size = rd;
    return true;
}

bool disk_load(Disk* out, Plat& plat, const char* path) {
    if (!out || !path) return false;
    static u8 buf[DISK_MAX_SIZE];
    size_t sz = 0;
    if (!read_file(plat, path, buf, DISK_MAX_SIZE, &sz)) {
        disk_guru("disk_load: failed to read %s", path);
        return false;
    }
    if (sz < sizeof(DiskHeader)) {
        disk_guru("disk_load: file too small %zu", sz);
        return false;
    }
    const DiskHeader* hdr = reinterpret_cast<const DiskHeader*>(buf);
    const u8* payload = buf + sizeof(DiskHeader);
    size_t payload_sz = sz - sizeof(DiskHeader);
    if (!disk_validate(hdr, payload, payload_sz)) {
        return false;
    }
    out->hdr = *hdr;
    out->payload = payload;
    out->payload_size = payload_sz;
    return true;
}

// ---------------------------------------------------------------------------
// Boing! physics toy implementation
// ---------------------------------------------------------------------------

constexpr i32 Q16_ONE     = 0x10000;
constexpr i32 Q16_HALF    = 0x8000;
constexpr i32 Q16_QUARTER = 0x4000;

void boing_init(BoingState& s, u32 room_w, u32 room_h) {
    std::memset(&s, 0, sizeof s);
    s.bx = (i32)room_w * Q16_HALF;
    s.by = (i32)room_h * Q16_QUARTER;
    s.vx = Q16_ONE / 2;
    s.vy = 0;
    s.rot = 0;
    s.rot_dir = 1;
    s.radius = 16 * Q16_ONE;
    s.left   = s.radius;
    s.right  = (i32)room_w * Q16_ONE - s.radius;
    s.floor  = (i32)room_h * Q16_ONE - s.radius;
    s.ceiling = s.radius;
    s.gravity = Q16_HALF / 2;
    s.elasticity = Q16_ONE;
    s.tick = 0;
}

void boing_tick(BoingState& s, const InputLine& in) {
    (void)in;
    s.tick++;

    s.bx += s.vx;
    if (s.bx <= s.left) {
        s.bx = s.left;
        s.vx = -s.vx;
        s.rot_dir = -s.rot_dir;
    } else if (s.bx >= s.right) {
        s.bx = s.right;
        s.vx = -s.vx;
        s.rot_dir = -s.rot_dir;
    }

    s.vy += s.gravity;
    s.by += s.vy;

    if (s.by >= s.floor) {
        s.by = s.floor;
        s.vy = -((s.vy * s.elasticity) >> 16);
    } else if (s.by <= s.ceiling) {
        s.by = s.ceiling;
        s.vy = -((s.vy * s.elasticity) >> 16);
    }

    s.rot = (u8)(s.rot + (s.rot_dir > 0 ? 1 : -1));
}

static void boing_append_rect(UiFrame* uf, float x0, float y0, float w, float h, u8 pal) {
    if (uf->nquad >= UI_QUAD_MAX) return;
    UiQuad* q = &uf->quads[uf->nquad++];
    q->x0 = x0; q->y0 = y0; q->x1 = x0 + w; q->y1 = y0 + h;
    q->u0 = 0; q->v0 = 0; q->u1 = 0; q->v1 = 0;
    q->pal = pal; q->pad[0] = q->pad[1] = q->pad[2] = 0;
}

void boing_render(const BoingState& s, RendCtx& r) {
    UiFrame uf = {};
    
    const u32 ball_x = (u32)(s.bx >> 16);
    const u32 ball_y = (u32)(s.by >> 16);
    const u32 ball_r = (u32)(s.radius >> 16);
    const u32 r_left   = (u32)(s.left   >> 16);
    const u32 r_right  = (u32)(s.right  >> 16);
    const u32 r_floor  = (u32)(s.floor  >> 16);
    const u32 r_ceiling= (u32)(s.ceiling>> 16);
    const u32 w = 2;

    boing_append_rect(&uf, (float)r_left, (float)r_ceiling, (float)(r_right - r_left), (float)w, 12);
    boing_append_rect(&uf, (float)r_left, (float)(r_floor - w), (float)(r_right - r_left), (float)w, 12);
    boing_append_rect(&uf, (float)r_left, (float)r_ceiling, (float)w, (float)(r_floor - r_ceiling), 12);
    boing_append_rect(&uf, (float)(r_right - w), (float)r_ceiling, (float)w, (float)(r_floor - r_ceiling), 12);

    boing_append_rect(&uf, (float)(ball_x - ball_r), (float)(ball_y - ball_r), (float)(ball_r * 2), (float)(ball_r * 2), 13);

    r_append_ui(r, uf);
}

// ---------------------------------------------------------------------------
// Gravity Marble disk implementation (FF #1123, M5)
// A marble rolls under gravity; pressing fire flips gravity direction.
// Collect all targets before time runs out.
// ---------------------------------------------------------------------------

constexpr i32 GRAV_ACCEL = Q16_ONE / 4;   // gravity acceleration per tick
constexpr i32 GRAV_MAX_SPEED = Q16_ONE * 2;  // terminal velocity

void gravity_marble_init(GravityState& s, u32 room_w, u32 room_h) {
    std::memset(&s, 0, sizeof s);
    s.mx = (i32)room_w * Q16_HALF;
    s.my = (i32)room_h * Q16_QUARTER;
    s.vx = 0;
    s.vy = 0;
    s.grav_dir = 0;          // down
    s.flip_cooldown = 0;
    s.radius = 12 * Q16_ONE;
    s.left   = s.radius;
    s.right  = (i32)room_w * Q16_ONE - s.radius;
    s.floor  = (i32)room_h * Q16_ONE - s.radius;
    s.ceiling = s.radius;
    s.friction = Q16_ONE - (Q16_ONE / 32);  // ~3% damping per tick
    s.elasticity = Q16_ONE;  // perfectly elastic bounces
    s.collected = 0;
    s.target_count = 4;
    // Four targets in the corners
    s.tx[0] = (i32)room_w * Q16_ONE - s.radius; s.ty[0] = s.radius;           // top-right
    s.tx[1] = s.radius;                            s.ty[1] = s.floor;          // bottom-left
    s.tx[2] = (i32)room_w * Q16_ONE - s.radius; s.ty[2] = s.floor;             // bottom-right
    s.tx[3] = s.radius;                            s.ty[3] = s.ceiling;        // top-left
    s.tick = 0;
}

void gravity_marble_tick(GravityState& s, const InputLine& in) {
    s.tick++;
    if (s.flip_cooldown > 0) s.flip_cooldown--;

    // Apply gravity in the current direction
    switch (s.grav_dir) {
        case 0: s.vy += GRAV_ACCEL; break;   // down
        case 1: s.vy -= GRAV_ACCEL; break;   // up
        case 2: s.vx -= GRAV_ACCEL; break;   // left
        case 3: s.vx += GRAV_ACCEL; break;   // right
    }

    // Clamp velocity to terminal speed
    if (s.vx >  GRAV_MAX_SPEED) s.vx =  GRAV_MAX_SPEED;
    if (s.vx < -GRAV_MAX_SPEED) s.vx = -GRAV_MAX_SPEED;
    if (s.vy >  GRAV_MAX_SPEED) s.vy =  GRAV_MAX_SPEED;
    if (s.vy < -GRAV_MAX_SPEED) s.vy = -GRAV_MAX_SPEED;

    // Apply friction
    s.vx = (s.vx * s.friction) >> 16;
    s.vy = (s.vy * s.friction) >> 16;

    // Move marble
    s.mx += s.vx;
    s.my += s.vy;

    // Wall collisions (bounce with damping)
    if (s.mx <= s.left) {
        s.mx = s.left;
        s.vx = -((s.vx * s.elasticity) >> 16);
    } else if (s.mx >= s.right) {
        s.mx = s.right;
        s.vx = -((s.vx * s.elasticity) >> 16);
    }
    if (s.my <= s.ceiling) {
        s.my = s.ceiling;
        s.vy = -((s.vy * s.elasticity) >> 16);
    } else if (s.my >= s.floor) {
        s.my = s.floor;
        s.vy = -((s.vy * s.elasticity) >> 16);
    }

    // Fire flips gravity (with cooldown to prevent spam)
    if ((in.fire & FIRE_BIT) && s.flip_cooldown == 0) {
        s.grav_dir = (u8)((s.grav_dir + 1) % 4);
        s.flip_cooldown = 30;   // ~0.6 s at 50 Hz
    }

    // Collect targets (marble center within radius of target)
    for (u32 i = 0; i < s.target_count; i++) {
        if (s.tx[i] == 0 && s.ty[i] == 0) continue;  // already collected
        i32 dx = s.mx - s.tx[i];
        i32 dy = s.my - s.ty[i];
        i32 dist2 = (dx * dx + dy * dy) >> 16;  // approximate squared distance
        if (dist2 <= (s.radius * s.radius) >> 16) {
            s.tx[i] = 0;
            s.ty[i] = 0;
            s.collected++;
        }
    }
}

static void grav_append_rect(UiFrame* uf, float x0, float y0, float w, float h, u8 pal) {
    if (uf->nquad >= UI_QUAD_MAX) return;
    UiQuad* q = &uf->quads[uf->nquad++];
    q->x0 = x0; q->y0 = y0; q->x1 = x0 + w; q->y1 = y0 + h;
    q->u0 = 0; q->v0 = 0; q->u1 = 0; q->v1 = 0;
    q->pal = pal; q->pad[0] = q->pad[1] = q->pad[2] = 0;
}

void gravity_marble_render(const GravityState& s, RendCtx& r) {
    UiFrame uf = {};

    const u32 m_x = (u32)(s.mx >> 16);
    const u32 m_y = (u32)(s.my >> 16);
    const u32 m_r = (u32)(s.radius >> 16);
    const u32 r_left   = (u32)(s.left   >> 16);
    const u32 r_right  = (u32)(s.right  >> 16);
    const u32 r_floor  = (u32)(s.floor  >> 16);
    const u32 r_ceiling= (u32)(s.ceiling>> 16);
    const u32 w = 2;

    // Walls (palette 12 = edge)
    grav_append_rect(&uf, (float)r_left, (float)r_ceiling, (float)(r_right - r_left), (float)w, 12);
    grav_append_rect(&uf, (float)r_left, (float)(r_floor - w), (float)(r_right - r_left), (float)w, 12);
    grav_append_rect(&uf, (float)r_left, (float)r_ceiling, (float)w, (float)(r_floor - r_ceiling), 12);
    grav_append_rect(&uf, (float)(r_right - w), (float)r_ceiling, (float)w, (float)(r_floor - r_ceiling), 12);

    // Marble (palette 7 = highlight)
    grav_append_rect(&uf, (float)(m_x - m_r), (float)(m_y - m_r), (float)(m_r * 2), (float)(m_r * 2), 7);

    // Targets (palette 4 = site, collected ones fade to palette 1 = dim)
    for (u32 i = 0; i < s.target_count; i++) {
        if (s.tx[i] == 0 && s.ty[i] == 0) continue;  // collected
        u8 pal = 4;
        grav_append_rect(&uf, (float)((u32)(s.tx[i] >> 16)) - m_r, (float)((u32)(s.ty[i] >> 16)) - m_r, (float)(m_r * 2), (float)(m_r * 2), pal);
    }

    r_append_ui(r, uf);
}

bool disk_tick(Disk& d, Plat& plat, const InputLine& in, struct Audio& aud) {
    (void)plat; (void)aud;
    if (d.hdr.kind == DISK_BOING) {
        BoingState* s = reinterpret_cast<BoingState*>(const_cast<u8*>(d.payload));
        boing_tick(*s, in);
        return true;
    }
    if (d.hdr.kind == DISK_MARCHERS) {
        MarchersState* m = reinterpret_cast<MarchersState*>(const_cast<u8*>(d.payload));
        marchers_tick(*m);
        return true;
    }
    if (d.hdr.kind == DISK_GRAVITY) {
        GravityState* s = reinterpret_cast<GravityState*>(const_cast<u8*>(d.payload));
        gravity_marble_tick(*s, in);
        return true;
    }
    return false;
}

void disk_render(Disk& d, struct RendCtx& r) {
    if (d.hdr.kind == DISK_BOING) {
        BoingState* s = reinterpret_cast<BoingState*>(const_cast<u8*>(d.payload));
        boing_render(*s, r);
    }
    if (d.hdr.kind == DISK_MARCHERS) {
        MarchersState* m = reinterpret_cast<MarchersState*>(const_cast<u8*>(d.payload));
        marchers_render(*m, r);
    }
    if (d.hdr.kind == DISK_GRAVITY) {
        GravityState* s = reinterpret_cast<GravityState*>(const_cast<u8*>(d.payload));
        gravity_marble_render(*s, r);
    }
}

