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

inline const std::array<SpacePreset, 10>& getPresets()
{
    static const std::array<SpacePreset, 10> presets = {{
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
            "Piedra caliza pulida, mármol, vitrales y bancas de madera.",
            "Muy Baja (α ~ 0.04 - 0.08): Reflexión masiva; el aire absorbe agudos en la cola.",
            0.08f,
            "Diseño sonoro: El Pre-Delay de 48 ms separa la fuente seca del inmenso recinto, creando sensación de altura y solemnidad.",
            BinaryData::catedral_jpg,
            BinaryData::catedral_jpgSize
        },
        {
            "Cueva",
            "Caverna Subterránea Natural",
            0.0f,   // Input dB
            35.0f,  // Pre-Delay ms
            3.60f,  // Decay s
            68.0f,  // Absorción % (roca húmeda e irregular dispersa y oscurece agudos)
            45.0f,  // Dry/Wet %
            0.0f,   // Output dB
            0.85f,
            "Volumen ~6,500 m3 | Techo irregular de 12 m",
            "Roca caliza húmeda, estalactitas y agua estancada.",
            "Media-Baja (α ~ 0.12 - 0.22): Geometría irregular difunde agudos y refuerza graves.",
            0.22f,
            "Diseño sonoro: Alta absorción en frecuencias altas simula la humedad y rugosidad de la roca, ideal para atmósferas oscuras.",
            BinaryData::cueva_jpg,
            BinaryData::cueva_jpgSize
        },
        {
            "Baño",
            "Cuarto Pequeño con Azulejos",
            0.0f,   // Input dB
            6.0f,   // Pre-Delay ms (paredes muy cercanas)
            0.85f,  // Decay s
            12.0f,  // Absorción % (superficies duras muy brillantes)
            32.0f,  // Dry/Wet %
            0.0f,   // Output dB
            0.22f,
            "Volumen ~18 m3 | Techo plano de 2.5 m",
            "Azulejo cerámico esmaltado, vidrio templado, porcelana y espejo.",
            "Mínima en agudos (α ~ 0.02 - 0.05): Superficies rígidas reflejan casi todo el espectro.",
            0.05f,
            "Diseño sonoro: Pre-Delay mínimo (6 ms) y poca absorción producen reflexiones brillantes y rápidas típicas de espacios domésticos.",
            BinaryData::bano_jpg,
            BinaryData::bano_jpgSize
        },
        {
            "Oficina",
            "Espacio Corporativo Acondicionado",
            0.0f,   // Input dB
            4.0f,   // Pre-Delay ms
            0.45f,  // Decay s (muy controlado)
            74.0f,  // Absorción % (plafón acústico y alfombra absorben mucho)
            22.0f,  // Dry/Wet %
            0.0f,   // Output dB
            0.18f,
            "Volumen ~95 m3 | Techo modular de 2.8 m",
            "Alfombra de pelo corto, plafón acústico poroso, vidrio y drywall.",
            "Alta (α ~ 0.45 - 0.70): Materiales porosos absorben energía rápidamente.",
            0.68f,
            "Diseño sonoro: Decay corto (0.45 s) y alta absorción logran realismo cotidiano para diálogos, foley y doblaje cercano.",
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
            "Alfombra gruesa, papel tapiz vinílico, puertas de madera y yeso.",
            "Media (α ~ 0.25 - 0.38): El piso absorbe, pero las paredes paralelas sostienen ecos laterales.",
            0.38f,
            "Diseño sonoro: El Pre-Delay de 22 ms sugiere distancia longitudinal por el corredor mientras la alfombra suaviza el brillo.",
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
            "Volumen ~12,000 m3 | Techo metálico de 10 m",
            "Concreto pulido, bloques de cemento, vigas de acero y lámina.",
            "Baja (α ~ 0.06 - 0.14): Superficies industriales duras generan una cola amplia y presente.",
            0.14f,
            "Diseño sonoro: Espacio amplio con reflexiones definidas en medios-agudos; excelente para percusión, impactos y ambientes urbanos.",
            BinaryData::bodega_jpg,
            BinaryData::bodega_jpgSize
        },
        {
            "Interior Auto",
            "Cabina Compacta de Vehículo",
            0.0f,   // Input dB
            2.0f,   // Pre-Delay ms (cabina ultracercana)
            0.25f,  // Decay s (muy corto)
            62.0f,  // Absorción % (tapicería + alfombra absorben agudos, vidrio refleja)
            26.0f,  // Dry/Wet %
            0.0f,   // Output dB
            0.12f,
            "Volumen ~2.8 m3 | Cabina cerrada de 1.2 m alto",
            "Asientos acolchados, alfombra automotriz, tablero plástico y vidrios.",
            "Media-Alta (α ~ 0.45 - 0.62): Tapicería absorbe rápido; parabrisas da reflexiones tempranas.",
            0.55f,
            "Diseño sonoro: Decay mínimo (0.25 s) y Pre-Delay de 2 ms para diálogos dentro de un coche o música diegética en radio.",
            BinaryData::auto_jpg,
            BinaryData::auto_jpgSize
        },
        {
            "Subway",
            "Estación y Túnel Subterráneo",
            0.0f,   // Input dB
            28.0f,  // Pre-Delay ms
            2.40f,  // Decay s
            22.0f,  // Absorción % (azulejo y concreto muy reflectantes)
            44.0f,  // Dry/Wet %
            0.0f,   // Output dB
            0.78f,
            "Volumen ~4,500 m3 | Túnel abovedado de 6 m",
            "Azulejo cerámico curvo, concreto armado, acero y rieles.",
            "Muy Baja (α ~ 0.05 - 0.10): Paredes curvas y duras sostienen reflexiones metálicas y largas.",
            0.09f,
            "Diseño sonoro: Baja absorción en agudos y 28 ms de Pre-Delay recrean el eco característico de andenes y túneles de metro.",
            BinaryData::subway_jpg,
            BinaryData::subway_jpgSize
        },
        {
            "Teatro",
            "Auditorio y Sala Acústica",
            0.0f,   // Input dB
            26.0f,  // Pre-Delay ms
            1.65f,  // Decay s
            48.0f,  // Absorción % (butacas de terciopelo y cortinas equilibran la cola)
            34.0f,  // Dry/Wet %
            0.0f,   // Output dB
            0.72f,
            "Volumen ~5,200 m3 | Aforo ~600 butacas",
            "Butacas de terciopelo, madera acústica, cortinas pesadas y alfombra.",
            "Media (α ~ 0.35 - 0.50): Diseño acústico balanceado que mantiene inteligibilidad y calidez.",
            0.44f,
            "Diseño sonoro: Recinto grande pero controlado; ideal para voces en off, música en sala y escenas teatrales con claridad.",
            BinaryData::teatro_jpg,
            BinaryData::teatro_jpgSize
        },
        {
            "Ascensor",
            "Cabina Metálica Cerrada",
            0.0f,   // Input dB
            3.5f,   // Pre-Delay ms
            0.55f,  // Decay s
            18.0f,  // Absorción % (acero/madera/vidrio con poca absorción)
            38.0f,  // Dry/Wet %
            0.0f,   // Output dB
            0.16f,
            "Volumen ~4.2 m3 | Cabina 1.6 x 1.4 x 2.3 m",
            "Acero inoxidable, espejo, paneles laminados y piso de loseta.",
            "Baja (α ~ 0.08 - 0.15): Paredes paralelas cercanas generan resonancia en medios.",
            0.13f,
            "Diseño sonoro: Volumen diminuto con baja absorción; aporta el timbre encajonado típico de cabinas y espacios claustrofóbicos.",
            BinaryData::ascensor_jpg,
            BinaryData::ascensor_jpgSize
        }
    }};
    return presets;
}

} // namespace donkey
