#pragma once

#include <array>
#include <juce_core/juce_core.h>
#include <juce_graphics/juce_graphics.h>
#include "BinaryData.h"

namespace donkey
{

struct SpacePreset
{
    const char* name;
    const char* subtitle;

    // Fixed acoustic parameters for sound design
    float inputDb;
    float preDelayMs;
    float decaySec;
    float dampingPct;
    float dryWetPct;
    float outputDb;
    float erDensity;

    // Pedagogical technical sheet (lugar, materiales, nivel de absorción)
    const char* dimensions;
    const char* materials;
    const char* absorptionText;
    float absorptionCoeff; // 0.0 (reflective) -> 1.0 (absorbent)
    const char* pedagogicalNote;

    // BinaryData image helper
    const char* imageData;
    int imageSize;
};

inline const std::array<SpacePreset, 6>& getPresets()
{
    static const std::array<SpacePreset, 6> presets = {{
        {
            "Catedral",
            "Recinto Sacro Monumental",
            0.0f,   // Input dB
            48.0f,  // Pre-Delay ms (gran distancia a las primeras paredes)
            5.80f,  // Decay s (RT60 largo)
            38.0f,  // Absorción % (aire + madera de bancas atenúan agudos suaves)
            42.0f,  // Dry/Wet %
            0.0f,   // Output dB
            0.95f,  // ER density
            "Volumen ~28,000 m3 | Techo abovedado de 32 m",
            "Piedra caliza pulida, marmol, vitrales y bancas de madera.",
            "Muy Baja (alpha ~ 0.04 - 0.08): Reflexion masiva; el aire absorbe agudos en la cola.",
            0.08f,
            "Diseno sonoro: El Pre-Delay de 48 ms separa la fuente seca del inmenso recinto, creando sensacion de altura y solemnidad.",
            BinaryData::catedral_jpg,
            BinaryData::catedral_jpgSize
        },
        {
            "Cueva",
            "Caverna Subterranea Natural",
            0.0f,   // Input dB
            35.0f,  // Pre-Delay ms
            3.60f,  // Decay s
            68.0f,  // Absorción % (roca humeda e irregular dispersa y oscurece agudos)
            45.0f,  // Dry/Wet %
            0.0f,   // Output dB
            0.85f,
            "Volumen ~6,500 m3 | Techo irregular de 12 m",
            "Roca caliza humeda, estalactitas y agua estancada.",
            "Media-Baja (alpha ~ 0.12 - 0.22): Geometria irregular difunde agudos y refuerza graves.",
            0.22f,
            "Diseno sonoro: Alta absorcion en frecuencias altas simula la humedad y rugosidad de la roca, ideal para atmosferas oscuras.",
            BinaryData::cueva_jpg,
            BinaryData::cueva_jpgSize
        },
        {
            "Bano",
            "Cuarto Pequeno con Azulejos",
            0.0f,   // Input dB
            6.0f,   // Pre-Delay ms (paredes muy cercanas)
            0.85f,  // Decay s
            12.0f,  // Absorción % (superficies duras muy brillantes)
            32.0f,  // Dry/Wet %
            0.0f,   // Output dB
            0.22f,
            "Volumen ~18 m3 | Techo plano de 2.5 m",
            "Azulejo ceramico esmaltado, vidrio templado, porcelana y espejo.",
            "Minima en agudos (alpha ~ 0.02 - 0.05): Superficies rigidas reflejan casi todo el espectro.",
            0.05f,
            "Diseno sonoro: Pre-Delay minimo (6 ms) y poca absorcion producen reflexiones brillantes y rapidas tipicas de espacios domesticos.",
            BinaryData::bano_jpg,
            BinaryData::bano_jpgSize
        },
        {
            "Oficina",
            "Espacio Corporativo Acondicionado",
            0.0f,   // Input dB
            4.0f,   // Pre-Delay ms
            0.45f,  // Decay s (muy controlado)
            74.0f,  // Absorción % (plafon acustico y alfombra absorben mucho)
            22.0f,  // Dry/Wet %
            0.0f,   // Output dB
            0.18f,
            "Volumen ~95 m3 | Techo modular de 2.8 m",
            "Alfombra de pelo corto, plafon acustico poroso, vidrio y drywall.",
            "Alta (alpha ~ 0.45 - 0.70): Materiales porosos absorben energia rapidamente.",
            0.68f,
            "Diseno sonoro: Decay corto (0.45 s) y alta absorcion logran realismo cotidiano para dialogos, foley y doblaje cercano.",
            BinaryData::oficina_jpg,
            BinaryData::oficina_jpgSize
        },
        {
            "Pasillo Hotel",
            "Corredor Largo Alfombrado",
            0.0f,   // Input dB
            22.0f,  // Pre-Delay ms
            1.35f,  // Decay s
            54.0f,  // Absorción %
            36.0f,  // Dry/Wet %
            0.0f,   // Output dB
            0.55f,
            "Longitud ~38 m | Ancho 2.2 m | Alto 2.6 m",
            "Alfombra gruesa, papel tapiz vinilico, puertas de madera y yeso.",
            "Media (alpha ~ 0.25 - 0.38): El piso absorbe, pero las paredes paralelas sostienen ecos laterales.",
            0.38f,
            "Diseno sonoro: El Pre-Delay de 22 ms sugiere distancia longitudinal por el corredor mientras la alfombra suaviza el brillo.",
            BinaryData::pasillo_hotel_jpg,
            BinaryData::pasillo_hotel_jpgSize
        },
        {
            "Bodega",
            "Nave Industrial de Concreto",
            0.0f,   // Input dB
            32.0f,  // Pre-Delay ms
            2.80f,  // Decay s
            28.0f,  // Absorción % (concreto y metal reflejan medios-agudos)
            40.0f,  // Dry/Wet %
            0.0f,   // Output dB
            0.80f,
            "Volumen ~12,000 m3 | Techo metalico de 10 m",
            "Concreto pulido, bloques de cemento, vigas de acero y lamina.",
            "Baja (alpha ~ 0.06 - 0.14): Superficies industriales duras generan una cola amplia y presente.",
            0.14f,
            "Diseno sonoro: Espacio amplio con reflexiones definidas en medios-agudos; excelente para percusion, impactos y ambientes urbanos.",
            BinaryData::bodega_jpg,
            BinaryData::bodega_jpgSize
        }
    }};
    return presets;
}

} // namespace donkey
