#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <random>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <GL/gl.h>
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_opengl3.h"
#else
#include <SDL.h>
#include <SDL_opengl.h>
#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_opengl3.h"
#endif

#include "SistemaPanaderia.hpp"
#include "OrdenamientoProduccion.hpp"
#include "BenchmarkOrdenamiento.hpp"

namespace
{
    const std::string RUTA_PERSISTENCIA_JSON = "data/bakery_data.json";
    bool g_modoTecnico = false;
    constexpr double US_A_MS = 1.0 / 1000.0;

    // =========================================================================
    // SISTEMA DE DISENO GOOGLE STITCH ("Bakery System" - Minimalismo Calido)
    // =========================================================================
    namespace Paleta
    {
        const ImVec4 FONDO_LIENZO       = ImVec4(0.992f, 0.976f, 0.953f, 1.00f); // #FDF9F3
        const ImVec4 TARJETA            = ImVec4(1.000f, 1.000f, 1.000f, 1.00f); // #FFFFFF
        const ImVec4 SUPERFICIE_BAJA    = ImVec4(0.969f, 0.953f, 0.929f, 1.00f); // #F7F3ED
        const ImVec4 SUPERFICIE_TABLA   = ImVec4(0.953f, 0.925f, 0.882f, 1.00f); // #F3ECE1
        const ImVec4 SUPERFICIE_CODE    = ImVec4(0.945f, 0.929f, 0.906f, 1.00f); // #F1EDE7
        const ImVec4 BORDE              = ImVec4(0.898f, 0.847f, 0.773f, 1.00f); // #E5D8C5
        const ImVec4 HOVER_SUAVE        = ImVec4(0.980f, 0.961f, 0.933f, 1.00f); // #FAF5EE
        const ImVec4 SELECCION_FILA     = ImVec4(0.988f, 0.937f, 0.894f, 1.00f); // #FCEFE4

        const ImVec4 PRIMARIO           = ImVec4(0.557f, 0.290f, 0.004f, 1.00f); // #8E4A01
        const ImVec4 PRIMARIO_HOVER     = ImVec4(0.675f, 0.384f, 0.114f, 1.00f); // #AC621D
        const ImVec4 PRIMARIO_ACTIVO    = ImVec4(0.435f, 0.220f, 0.000f, 1.00f); // #6F3800
        const ImVec4 PRIMARIO_SUAVE     = ImVec4(1.000f, 0.863f, 0.769f, 1.00f); // #FFDCC4

        const ImVec4 SECUNDARIO_BARRA   = ImVec4(0.447f, 0.349f, 0.278f, 1.00f); // #725947
        const ImVec4 TEXTO              = ImVec4(0.110f, 0.110f, 0.094f, 1.00f); // #1C1C18
        const ImVec4 TEXTO_SUAVE        = ImVec4(0.431f, 0.337f, 0.267f, 1.00f); // #6E5644
        const ImVec4 TEXTO_CODIGO       = ImVec4(0.325f, 0.267f, 0.220f, 1.00f); // #534438
        const ImVec4 BLANCO             = ImVec4(1.000f, 1.000f, 1.000f, 1.00f);

        const ImVec4 EXITO_TEXTO        = ImVec4(0.000f, 0.420f, 0.184f, 1.00f); // #006B2F
        const ImVec4 EXITO_FONDO        = ImVec4(0.863f, 0.988f, 0.906f, 1.00f); // #DCFCE7
        const ImVec4 EXITO_FILA         = ImVec4(0.918f, 0.976f, 0.933f, 1.00f); // #EAF9EE

        const ImVec4 ALERTA_TEXTO       = ImVec4(0.706f, 0.325f, 0.035f, 1.00f); // #B45309
        const ImVec4 ALERTA_FONDO       = ImVec4(0.996f, 0.953f, 0.780f, 1.00f); // #FEF3C7
        const ImVec4 ALERTA_SUAVE       = ImVec4(0.996f, 0.949f, 0.918f, 1.00f); // #FEF2EA

        const ImVec4 ERROR_TEXTO        = ImVec4(0.729f, 0.102f, 0.102f, 1.00f); // #BA1A1A
        const ImVec4 ERROR_FONDO        = ImVec4(0.996f, 0.886f, 0.886f, 1.00f); // #FEE2E2

        const ImVec4 TOOLTIP_FONDO      = ImVec4(0.192f, 0.188f, 0.176f, 0.98f); // #31302D
        const ImVec4 TOOLTIP_TEXTO      = ImVec4(0.957f, 0.941f, 0.918f, 1.00f); // #F4F0EA
        const ImVec4 TOOLTIP_ACENTO     = ImVec4(1.000f, 0.718f, 0.502f, 1.00f); // #FFB780
    } // namespace Paleta

    struct FuentesUI
    {
        ImFont* cuerpo      = nullptr;
        ImFont* cuerpoBold  = nullptr;
        ImFont* titulo      = nullptr;
        ImFont* subtitulo   = nullptr;
        ImFont* kpi         = nullptr;
        ImFont* pequena     = nullptr;
        ImFont* pequenaBold = nullptr;
        ImFont* mono        = nullptr;
    };

    FuentesUI g_fuentes;

    const char* buscarPrimeraFuenteExistente(const char* const* rutas, size_t cantidad)
    {
        for (size_t i = 0; i < cantidad; ++i)
        {
            std::error_code ec;
            if (std::filesystem::exists(rutas[i], ec))
            {
                return rutas[i];
            }
        }
        return nullptr;
    }

    ImFont* cargarFuente(ImGuiIO& io, const char* ruta, float tamano)
    {
        if (ruta != nullptr)
        {
            ImFontConfig cfg;
            cfg.OversampleH = 2;
            cfg.OversampleV = 2;
            cfg.PixelSnapH = true;
            ImFont* f = io.Fonts->AddFontFromFileTTF(ruta, tamano, &cfg, io.Fonts->GetGlyphRangesDefault());
            if (f != nullptr)
            {
                return f;
            }
        }
        ImFontConfig cfgDef;
        cfgDef.SizePixels = tamano;
        return io.Fonts->AddFontDefault(&cfgDef);
    }

    /**
     * Configura jerarquia tipografica (Regular, Bold y Monospace) respetando Design Tokens de Stitch.
     */
    void configurarTipografiaLegible(ImGuiIO& io)
    {
        const char* candidatosRegular[] = {
            "/usr/share/fonts/truetype/ubuntu/Ubuntu-R.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/usr/share/fonts/truetype/liberation2/LiberationSans-Regular.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
            "C:\\Windows\\Fonts\\segoeui.ttf",
            "C:\\Windows\\Fonts\\arial.ttf",
            "/System/Library/Fonts/Supplemental/Arial.ttf",
            "/Library/Fonts/Arial.ttf"
        };
        const char* candidatosBold[] = {
            "/usr/share/fonts/truetype/ubuntu/Ubuntu-B.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
            "/usr/share/fonts/truetype/liberation2/LiberationSans-Bold.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
            "C:\\Windows\\Fonts\\segoeuib.ttf",
            "C:\\Windows\\Fonts\\arialbd.ttf",
            "/System/Library/Fonts/Supplemental/Arial Bold.ttf",
            "/Library/Fonts/Arial Bold.ttf"
        };
        const char* candidatosMono[] = {
            "/usr/share/fonts/truetype/ubuntu/UbuntuMono-R.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
            "/usr/share/fonts/truetype/liberation2/LiberationMono-Regular.ttf",
            "C:\\Windows\\Fonts\\consola.ttf",
            "/System/Library/Fonts/Menlo.ttc"
        };

        const char* rutaReg  = buscarPrimeraFuenteExistente(candidatosRegular, sizeof(candidatosRegular) / sizeof(candidatosRegular[0]));
        const char* rutaBold = buscarPrimeraFuenteExistente(candidatosBold, sizeof(candidatosBold) / sizeof(candidatosBold[0]));
        const char* rutaMono = buscarPrimeraFuenteExistente(candidatosMono, sizeof(candidatosMono) / sizeof(candidatosMono[0]));

        if (rutaBold == nullptr)
        {
            rutaBold = rutaReg;
        }
        if (rutaMono == nullptr)
        {
            rutaMono = rutaReg;
        }

        g_fuentes.cuerpo      = cargarFuente(io, rutaReg,  16.0f);
        g_fuentes.cuerpoBold  = cargarFuente(io, rutaBold, 16.0f);
        g_fuentes.titulo      = cargarFuente(io, rutaBold, 22.0f);
        g_fuentes.subtitulo   = cargarFuente(io, rutaBold, 18.0f);
        g_fuentes.kpi         = cargarFuente(io, rutaBold, 24.0f);
        g_fuentes.pequena     = cargarFuente(io, rutaReg,  13.5f);
        g_fuentes.pequenaBold = cargarFuente(io, rutaBold, 13.5f);
        g_fuentes.mono        = cargarFuente(io, rutaMono, 14.5f);

        io.FontDefault = g_fuentes.cuerpo;
    }

    /**
     * Aplica la paleta Stitch (#FDF9F3, #FFFFFF, #8E4A01) y radios redondeados en Dear ImGui.
     */
    void aplicarEstiloPanaderia()
    {
        ImGui::StyleColorsLight();
        ImGuiStyle& style = ImGui::GetStyle();

        style.WindowRounding    = 0.0f;
        style.ChildRounding     = 12.0f;
        style.FrameRounding     = 8.0f;
        style.PopupRounding     = 8.0f;
        style.ScrollbarRounding = 8.0f;
        style.GrabRounding      = 6.0f;
        style.TabRounding       = 8.0f;

        style.WindowBorderSize  = 0.0f;
        style.ChildBorderSize   = 1.0f;
        style.PopupBorderSize   = 1.0f;
        style.FrameBorderSize   = 1.0f;

        style.WindowPadding     = ImVec2(16.0f, 12.0f);
        style.FramePadding      = ImVec2(11.0f, 7.0f);
        style.CellPadding       = ImVec2(10.0f, 8.0f);
        style.ItemSpacing       = ImVec2(10.0f, 9.0f);
        style.ItemInnerSpacing  = ImVec2(6.0f, 4.0f);
        style.ScrollbarSize     = 14.0f;

        ImVec4* colors = style.Colors;
        colors[ImGuiCol_Text]                 = Paleta::TEXTO;
        colors[ImGuiCol_TextDisabled]         = Paleta::TEXTO_SUAVE;
        colors[ImGuiCol_WindowBg]             = Paleta::FONDO_LIENZO;
        colors[ImGuiCol_ChildBg]              = Paleta::TARJETA;
        colors[ImGuiCol_PopupBg]              = Paleta::TARJETA;
        colors[ImGuiCol_Border]               = Paleta::BORDE;
        colors[ImGuiCol_BorderShadow]         = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
        colors[ImGuiCol_FrameBg]              = Paleta::TARJETA;
        colors[ImGuiCol_FrameBgHovered]       = Paleta::HOVER_SUAVE;
        colors[ImGuiCol_FrameBgActive]        = Paleta::SUPERFICIE_BAJA;
        colors[ImGuiCol_TitleBg]              = Paleta::SUPERFICIE_TABLA;
        colors[ImGuiCol_TitleBgActive]        = Paleta::SUPERFICIE_TABLA;
        colors[ImGuiCol_ScrollbarBg]          = Paleta::SUPERFICIE_BAJA;
        colors[ImGuiCol_ScrollbarGrab]        = Paleta::BORDE;
        colors[ImGuiCol_ScrollbarGrabHovered] = Paleta::TEXTO_SUAVE;
        colors[ImGuiCol_ScrollbarGrabActive]  = Paleta::PRIMARIO;
        colors[ImGuiCol_CheckMark]            = Paleta::PRIMARIO;
        colors[ImGuiCol_SliderGrab]           = Paleta::PRIMARIO;
        colors[ImGuiCol_SliderGrabActive]     = Paleta::PRIMARIO_ACTIVO;
        colors[ImGuiCol_Button]               = Paleta::TARJETA;
        colors[ImGuiCol_ButtonHovered]        = Paleta::HOVER_SUAVE;
        colors[ImGuiCol_ButtonActive]         = Paleta::SUPERFICIE_TABLA;
        colors[ImGuiCol_Header]               = Paleta::SELECCION_FILA;
        colors[ImGuiCol_HeaderHovered]        = Paleta::HOVER_SUAVE;
        colors[ImGuiCol_HeaderActive]         = Paleta::SELECCION_FILA;
        colors[ImGuiCol_Separator]            = Paleta::BORDE;
        colors[ImGuiCol_TableHeaderBg]        = Paleta::SUPERFICIE_TABLA;
        colors[ImGuiCol_TableBorderStrong]    = Paleta::BORDE;
        colors[ImGuiCol_TableBorderLight]     = Paleta::BORDE;
        colors[ImGuiCol_TableRowBg]           = Paleta::TARJETA;
        colors[ImGuiCol_TableRowBgAlt]        = Paleta::FONDO_LIENZO;
        colors[ImGuiCol_NavCursor]            = Paleta::PRIMARIO;
        colors[ImGuiCol_NavWindowingHighlight] = Paleta::PRIMARIO_HOVER;
        colors[ImGuiCol_NavWindowingDimBg]    = ImVec4(0.110f, 0.110f, 0.102f, 0.25f);
    }

    // =========================================================================
    // COMPONENTES VISUALES REUTILIZABLES Y TOOLTIPS DUALES (USUARIO / TECNICO)
    // =========================================================================

    void mostrarTooltip(const char* titulo, const char* detalle, bool esTecnico)
    {
        if (!ImGui::BeginTooltip())
        {
            return;
        }
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 pMin = ImGui::GetWindowPos();
        const ImVec2 pMax = ImVec2(pMin.x + ImGui::GetWindowSize().x, pMin.y + ImGui::GetWindowSize().y);
        dl->AddRectFilled(pMin, pMax, ImGui::ColorConvertFloat4ToU32(Paleta::TOOLTIP_FONDO), 8.0f);
        dl->AddRect(pMin, pMax, ImGui::ColorConvertFloat4ToU32(Paleta::PRIMARIO_HOVER), 8.0f);

        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 24.0f);
        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PushFont(g_fuentes.pequenaBold);
        }
        ImGui::TextColored(Paleta::TOOLTIP_ACENTO, "%s \xC2\xB7 %s",
                           esTecnico ? "Detalle Tecnico" : "Ayuda", titulo);
        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PopFont();
        }
        ImGui::Spacing();
        if (g_fuentes.pequena != nullptr)
        {
            ImGui::PushFont(g_fuentes.pequena);
        }
        ImGui::TextColored(Paleta::TOOLTIP_TEXTO, "%s", detalle);
        if (g_fuentes.pequena != nullptr)
        {
            ImGui::PopFont();
        }
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }

    void mostrarTooltipTecnico(const char* tituloTec, const char* detalleTec)
    {
        mostrarTooltip(tituloTec, detalleTec, true);
    }

    void iconoAyudaDual(const char* id,
                        const char* tituloUsr, const char* detalleUsr,
                        const char* tituloTec, const char* detalleTec)
    {
        const float em = ImGui::GetFontSize();
        const float diametro = std::max(18.0f, em * 1.15f);
        const ImVec2 pos = ImGui::GetCursorScreenPos();

        ImGui::InvisibleButton(id, ImVec2(diametro, diametro));
        const bool hover = ImGui::IsItemHovered();
        const bool focused = ImGui::IsItemFocused();
        const bool resaltado = hover || focused;

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 centro(pos.x + diametro * 0.5f, pos.y + diametro * 0.5f);
        const float radio = diametro * 0.46f;

        const ImU32 colFondo = ImGui::ColorConvertFloat4ToU32(
            resaltado ? Paleta::PRIMARIO : Paleta::SUPERFICIE_CODE
        );
        const ImU32 colBorde = ImGui::ColorConvertFloat4ToU32(
            resaltado ? Paleta::PRIMARIO : Paleta::BORDE
        );
        const ImU32 colTexto = ImGui::ColorConvertFloat4ToU32(
            resaltado ? Paleta::BLANCO : Paleta::TEXTO_SUAVE
        );

        dl->AddCircleFilled(centro, radio, colFondo, 20);
        dl->AddCircle(centro, radio, colBorde, 20, 1.0f);
        if (focused)
        {
            dl->AddCircle(centro, radio + 2.5f, ImGui::ColorConvertFloat4ToU32(Paleta::PRIMARIO_HOVER), 20, 2.0f);
        }

        ImFont* f = (g_fuentes.pequenaBold != nullptr) ? g_fuentes.pequenaBold : ImGui::GetFont();
        const float fontSz = f->FontSize * 0.92f;
        const ImVec2 txtSz = f->CalcTextSizeA(fontSz, FLT_MAX, 0.0f, "?");
        dl->AddText(f, fontSz,
                    ImVec2(centro.x - txtSz.x * 0.5f, centro.y - txtSz.y * 0.52f),
                    colTexto, "?");

        if (resaltado)
        {
            const bool usarTec = g_modoTecnico || tituloUsr == nullptr || detalleUsr == nullptr;
            const char* tit = usarTec ? tituloTec : tituloUsr;
            const char* det = usarTec ? detalleTec : detalleUsr;
            if (tit != nullptr && det != nullptr)
            {
                mostrarTooltip(tit, det, usarTec);
            }
        }
    }

    void iconoInfoTecnica(const char* id, const char* tituloTec, const char* detalleTec)
    {
        iconoAyudaDual(id, nullptr, nullptr, tituloTec, detalleTec);
    }

    void dibujarPill(const char* texto, ImVec4 fondo, ImVec4 colorTexto, ImFont* fuente = nullptr, bool conPunto = false)
    {
        ImFont* f = (fuente != nullptr) ? fuente : ((g_fuentes.pequenaBold != nullptr) ? g_fuentes.pequenaBold : ImGui::GetFont());
        ImGui::PushFont(f);

        const float padX = 9.0f;
        const float padY = 4.0f;
        const float puntoW = conPunto ? 11.0f : 0.0f;
        const ImVec2 txtSz = ImGui::CalcTextSize(texto);
        const ImVec2 size(txtSz.x + padX * 2.0f + puntoW, txtSz.y + padY * 2.0f);
        const ImVec2 pos = ImGui::GetCursorScreenPos();

        ImGui::Dummy(size);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float radio = size.y * 0.5f;
        dl->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y),
                          ImGui::ColorConvertFloat4ToU32(fondo), radio);

        float textX = pos.x + padX;
        if (conPunto)
        {
            dl->AddCircleFilled(ImVec2(pos.x + padX + 3.5f, pos.y + size.y * 0.5f),
                                3.5f, ImGui::ColorConvertFloat4ToU32(colorTexto), 12);
            textX += puntoW;
        }
        dl->AddText(ImVec2(textX, pos.y + padY),
                    ImGui::ColorConvertFloat4ToU32(colorTexto), texto);

        ImGui::PopFont();
    }

    void dibujarBannerEstado(const char* texto, bool exito,
                             const char* tituloTec = nullptr, const char* detalleTec = nullptr,
                             const char* tituloUsr = nullptr, const char* detalleUsr = nullptr)
    {
        const ImVec4 fondo = exito ? Paleta::EXITO_FONDO : Paleta::ERROR_FONDO;
        const ImVec4 fg    = exito ? Paleta::EXITO_TEXTO : Paleta::ERROR_TEXTO;

        ImGui::PushStyleColor(ImGuiCol_ChildBg, fondo);
        ImGui::PushStyleColor(ImGuiCol_Border, fg);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 8.0f));
        ImGui::BeginChild("##BannerEstado", ImVec2(0.0f, 0.0f),
                          ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_Borders);
        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PushFont(g_fuentes.pequenaBold);
        }
        ImGui::TextColored(fg, "%s", texto);
        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PopFont();
        }
        if ((tituloTec != nullptr && detalleTec != nullptr) || (tituloUsr != nullptr && detalleUsr != nullptr))
        {
            ImGui::SameLine();
            iconoAyudaDual("##InfoBanner", tituloUsr, detalleUsr, tituloTec, detalleTec);
        }
        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor(2);
    }

    bool botonPrimario(const char* label, const ImVec2& size = ImVec2(0.0f, 0.0f))
    {
        ImGui::PushStyleColor(ImGuiCol_Button,        Paleta::PRIMARIO);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Paleta::PRIMARIO_HOVER);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,  Paleta::PRIMARIO_ACTIVO);
        ImGui::PushStyleColor(ImGuiCol_Text,          Paleta::BLANCO);
        ImGui::PushStyleColor(ImGuiCol_Border,        Paleta::PRIMARIO);
        if (g_fuentes.cuerpoBold != nullptr)
        {
            ImGui::PushFont(g_fuentes.cuerpoBold);
        }
        const bool clicked = ImGui::Button(label, size);
        if (g_fuentes.cuerpoBold != nullptr)
        {
            ImGui::PopFont();
        }
        ImGui::PopStyleColor(5);
        return clicked;
    }

    bool botonSecundario(const char* label, const ImVec2& size = ImVec2(0.0f, 0.0f))
    {
        ImGui::PushStyleColor(ImGuiCol_Button,        Paleta::TARJETA);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Paleta::SUPERFICIE_BAJA);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,  Paleta::SUPERFICIE_TABLA);
        ImGui::PushStyleColor(ImGuiCol_Text,          Paleta::TEXTO);
        ImGui::PushStyleColor(ImGuiCol_Border,        Paleta::BORDE);
        const bool clicked = ImGui::Button(label, size);
        ImGui::PopStyleColor(5);
        return clicked;
    }

    bool botonPeligro(const char* label, const ImVec2& size = ImVec2(0.0f, 0.0f))
    {
        ImGui::PushStyleColor(ImGuiCol_Button,        Paleta::ERROR_FONDO);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.980f, 0.780f, 0.780f, 1.00f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.950f, 0.680f, 0.680f, 1.00f));
        ImGui::PushStyleColor(ImGuiCol_Text,          Paleta::ERROR_TEXTO);
        ImGui::PushStyleColor(ImGuiCol_Border,        Paleta::ERROR_TEXTO);
        const bool clicked = ImGui::Button(label, size);
        ImGui::PopStyleColor(5);
        return clicked;
    }

    void comenzarTarjeta(const char* id, const ImVec2& size, bool autoResizeY = false,
                         ImGuiWindowFlags winFlags = 0)
    {
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Paleta::TARJETA);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 12.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.0f, 14.0f));
        ImGuiChildFlags cFlags = ImGuiChildFlags_Borders;
        if (autoResizeY)
        {
            cFlags |= ImGuiChildFlags_AutoResizeY;
        }
        ImGui::BeginChild(id, size, cFlags, winFlags);
    }

    void terminarTarjeta()
    {
        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor();
    }

    void comenzarCajaSuave(const char* id, const ImVec2& size = ImVec2(0.0f, 0.0f),
                           ImVec4 bg = Paleta::SUPERFICIE_BAJA, bool autoResizeY = true)
    {
        ImGui::PushStyleColor(ImGuiCol_ChildBg, bg);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 10.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 10.0f));
        ImGuiChildFlags cFlags = ImGuiChildFlags_Borders;
        if (autoResizeY)
        {
            cFlags |= ImGuiChildFlags_AutoResizeY;
        }
        ImGui::BeginChild(id, size, cFlags);
    }

    void terminarCajaSuave()
    {
        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor();
    }

    void dibujarEncabezadoSeccion(const char* titulo, const char* subtitulo,
                                  const char* idTooltip,
                                  const char* tituloUsr, const char* detalleUsr,
                                  const char* tituloTec, const char* detalleTec)
    {
        if (g_fuentes.titulo != nullptr)
        {
            ImGui::PushFont(g_fuentes.titulo);
        }
        ImGui::TextColored(Paleta::TEXTO, "%s", titulo);
        if (g_fuentes.titulo != nullptr)
        {
            ImGui::PopFont();
        }
        ImGui::SameLine();
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 3.0f);
        iconoAyudaDual(idTooltip, tituloUsr, detalleUsr, tituloTec, detalleTec);

        if (subtitulo != nullptr && subtitulo[0] != '\0')
        {
            if (g_fuentes.pequena != nullptr)
            {
                ImGui::PushFont(g_fuentes.pequena);
            }
            ImGui::TextColored(Paleta::TEXTO_SUAVE, "%s", subtitulo);
            if (g_fuentes.pequena != nullptr)
            {
                ImGui::PopFont();
            }
        }
    }

    void dibujarTarjetaKPI(const char* id, float ancho, const char* etiqueta,
                           const char* valor, const char* subtitulo,
                           ImVec4 colorValor = Paleta::TEXTO,
                           const char* tituloTec = nullptr, const char* detalleTec = nullptr,
                           const char* tituloUsr = nullptr, const char* detalleUsr = nullptr)
    {
        comenzarTarjeta(id, ImVec2(ancho, 0.0f), true);
        if (g_fuentes.pequena != nullptr)
        {
            ImGui::PushFont(g_fuentes.pequena);
        }
        ImGui::TextColored(Paleta::TEXTO_SUAVE, "%s", etiqueta);
        if (g_fuentes.pequena != nullptr)
        {
            ImGui::PopFont();
        }
        if (g_fuentes.kpi != nullptr)
        {
            ImGui::PushFont(g_fuentes.kpi);
        }
        ImGui::TextColored(colorValor, "%s", valor);
        if (g_fuentes.kpi != nullptr)
        {
            ImGui::PopFont();
        }
        if (subtitulo != nullptr && subtitulo[0] != '\0')
        {
            if (g_fuentes.pequenaBold != nullptr)
            {
                ImGui::PushFont(g_fuentes.pequenaBold);
            }
            ImGui::TextColored(Paleta::TEXTO_SUAVE, "%s", subtitulo);
            if (g_fuentes.pequenaBold != nullptr)
            {
                ImGui::PopFont();
            }
        }
        if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows))
        {
            const bool usarTec = g_modoTecnico || tituloUsr == nullptr || detalleUsr == nullptr;
            const char* tit = usarTec ? tituloTec : tituloUsr;
            const char* det = usarTec ? detalleTec : detalleUsr;
            if (tit != nullptr && det != nullptr)
            {
                mostrarTooltip(tit, det, usarTec);
            }
        }
        terminarTarjeta();
    }

    void etiquetarCampo(const char* etiqueta)
    {
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(Paleta::TEXTO_SUAVE, "%s:", etiqueta);
        ImGui::SameLine();
    }

    bool campoTextoAntes(const char* etiqueta, const char* id, char* buf, size_t tam,
                         float ancho = -1.0f, ImGuiInputTextFlags flags = 0)
    {
        etiquetarCampo(etiqueta);
        ImGui::SetNextItemWidth(ancho);
        return ImGui::InputText(id, buf, tam, flags);
    }

    bool campoEnteroAntes(const char* etiqueta, const char* id, int* val,
                          float ancho, int paso = 1, int pasoRapido = 10)
    {
        const ImGuiStyle& st = ImGui::GetStyle();
        const float em = ImGui::GetFontSize();
        const float minAncho = (paso > 0)
            ? (2.0f * st.FramePadding.x + 3.4f * em + 2.0f * (ImGui::GetFrameHeight() + st.ItemInnerSpacing.x))
            : (2.0f * st.FramePadding.x + 2.2f * em);
        etiquetarCampo(etiqueta);
        ImGui::SetNextItemWidth(std::max(ancho, minAncho));
        return ImGui::InputInt(id, val, paso, pasoRapido);
    }

    bool campoDecimalAntes(const char* etiqueta, const char* id, float* val,
                           float ancho, float paso = 0.0f, float pasoRapido = 0.0f, const char* fmt = "%.2f")
    {
        const ImGuiStyle& st = ImGui::GetStyle();
        const float em = ImGui::GetFontSize();
        const float minAncho = (paso > 0.0f)
            ? (2.0f * st.FramePadding.x + 3.8f * em + 2.0f * (ImGui::GetFrameHeight() + st.ItemInnerSpacing.x))
            : (2.0f * st.FramePadding.x + 3.0f * em);
        etiquetarCampo(etiqueta);
        ImGui::SetNextItemWidth(std::max(ancho, minAncho));
        return ImGui::InputFloat(id, val, paso, pasoRapido, fmt);
    }

    bool campoComboAntes(const char* etiqueta, const char* id, int* idx,
                         const char* const items[], int count, float ancho = -1.0f)
    {
        etiquetarCampo(etiqueta);
        ImGui::SetNextItemWidth(ancho);
        return ImGui::Combo(id, idx, items, count);
    }

    bool comenzarComboAntes(const char* etiqueta, const char* id, const char* preview, float ancho = -1.0f)
    {
        etiquetarCampo(etiqueta);
        ImGui::SetNextItemWidth(ancho);
        return ImGui::BeginCombo(id, preview);
    }

    /**
     * Control deslizante estilo Stitch: etiqueta y valor en terracota arriba, pista suave #F7F3ED con
     * barra de progreso marcada y selector circular.
     */
    void sliderStitch(const char* id, const char* etiqueta, float* valor,
                      float vMin, float vMax, const char* sufijo, int decimales,
                      float ancho = 0.0f)
    {
        const float em = ImGui::GetFontSize();
        const float w = (ancho > 0.0f) ? ancho : ImGui::GetContentRegionAvail().x;
        const float altoCaja = std::max(30.0f, em * 1.9f);
        const float alphaUI = ImGui::GetStyle().Alpha;

        auto toU32Alpha = [&](ImVec4 c) -> ImU32 {
            c.w *= alphaUI;
            return ImGui::ColorConvertFloat4ToU32(c);
        };

        ImGui::BeginGroup();

        char valBuf[32];
        std::snprintf(valBuf, sizeof(valBuf), "%.*f%s", decimales, static_cast<double>(*valor), sufijo);

        const float filaX0 = ImGui::GetCursorScreenPos().x;
        ImGui::TextColored(Paleta::TEXTO, "%s", etiqueta);

        ImFont* fVal = (g_fuentes.cuerpoBold != nullptr) ? g_fuentes.cuerpoBold : ImGui::GetFont();
        ImGui::PushFont(fVal);
        const float valW = ImGui::CalcTextSize(valBuf).x;
        const float targetValX = filaX0 + w - valW;
        if (targetValX > ImGui::GetItemRectMax().x + 8.0f)
        {
            ImGui::SameLine(targetValX - ImGui::GetWindowPos().x);
        }
        else
        {
            ImGui::SameLine();
        }
        ImGui::TextColored(Paleta::PRIMARIO, "%s", valBuf);
        ImGui::PopFont();

        const ImVec2 boxPos = ImGui::GetCursorScreenPos();
        ImGui::InvisibleButton(id, ImVec2(w, altoCaja));
        const bool hovered = ImGui::IsItemHovered();
        const bool active  = ImGui::IsItemActive();
        const bool focused = ImGui::IsItemFocused();

        const float padH = 14.0f;
        const float trackX0 = boxPos.x + padH;
        const float trackX1 = std::max(trackX0 + 16.0f, boxPos.x + w - padH);
        const float trackY  = boxPos.y + altoCaja * 0.5f;
        const float paso    = (decimales <= 0) ? 1.0f : (decimales == 1 ? 0.1f : 0.01f);

        if (active && ImGui::IsMouseDown(ImGuiMouseButton_Left) && vMax > vMin)
        {
            const float mouseT = std::clamp(
                (ImGui::GetIO().MousePos.x - trackX0) / (trackX1 - trackX0),
                0.0f, 1.0f
            );
            float nuevo = vMin + mouseT * (vMax - vMin);
            nuevo = std::round(nuevo / paso) * paso;
            *valor = std::clamp(nuevo, vMin, vMax);
        }

        if (focused && vMax > vMin)
        {
            const float pasoTecla = ImGui::GetIO().KeyShift ? (paso * 10.0f) : paso;
            if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow))
            {
                *valor = std::clamp(std::round((*valor - pasoTecla) / paso) * paso, vMin, vMax);
            }
            else if (ImGui::IsKeyPressed(ImGuiKey_RightArrow))
            {
                *valor = std::clamp(std::round((*valor + pasoTecla) / paso) * paso, vMin, vMax);
            }
            else if (ImGui::IsKeyPressed(ImGuiKey_Home))
            {
                *valor = vMin;
            }
            else if (ImGui::IsKeyPressed(ImGuiKey_End))
            {
                *valor = vMax;
            }
        }

        const float tNorm = (vMax > vMin)
            ? std::clamp((*valor - vMin) / (vMax - vMin), 0.0f, 1.0f)
            : 0.0f;
        const float knobX = trackX0 + tNorm * (trackX1 - trackX0);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        // Contenedor suave redondeado #F7F3ED
        dl->AddRectFilled(boxPos, ImVec2(boxPos.x + w, boxPos.y + altoCaja),
                          toU32Alpha(Paleta::SUPERFICIE_BAJA), 10.0f);
        if (focused)
        {
            dl->AddRect(boxPos, ImVec2(boxPos.x + w, boxPos.y + altoCaja),
                        toU32Alpha(Paleta::PRIMARIO), 10.0f, 0, 2.0f);
        }

        // Pista completa sin marcar
        const float trackHalfH = 3.5f;
        const ImVec2 trMin(trackX0, trackY - trackHalfH);
        const ImVec2 trMax(trackX1, trackY + trackHalfH);
        dl->AddRectFilled(trMin, trMax, toU32Alpha(ImVec4(0.925f, 0.914f, 0.898f, 1.00f)), trackHalfH);
        dl->AddRect(trMin, trMax, toU32Alpha(ImVec4(0.720f, 0.690f, 0.650f, 1.00f)), trackHalfH, 0, 1.0f);

        // Barra de progreso marcada detras del punto
        const ImVec4 colMarca = active ? Paleta::PRIMARIO_ACTIVO : ((hovered || focused) ? Paleta::PRIMARIO_HOVER : Paleta::PRIMARIO);
        if (knobX > trackX0 + 1.0f)
        {
            dl->AddRectFilled(trMin, ImVec2(knobX, trackY + trackHalfH),
                              toU32Alpha(colMarca), trackHalfH);
        }

        // Halo sutil en hover/drag/foco y punto circular terracota
        const float knobR = std::clamp(em * 0.46f, 7.0f, 9.5f);
        if (hovered || active || focused)
        {
            dl->AddCircleFilled(ImVec2(knobX, trackY), knobR + 4.5f,
                                toU32Alpha(ImVec4(0.557f, 0.290f, 0.004f, 0.16f)), 24);
        }
        dl->AddCircleFilled(ImVec2(knobX, trackY), knobR, toU32Alpha(colMarca), 24);

        ImGui::EndGroup();
    }

    // =========================================================================
    // HELPERS NO TECNICOS DE MAPEO (INTERFAZ AMIGABLE + DETALLE EN TOOLTIP)
    // =========================================================================

    const char* nombreAmigableMetodo(Bakery::AlgoritmoOrdenamiento algo)
    {
        switch (algo)
        {
            case Bakery::AlgoritmoOrdenamiento::INSERTION_SORT: return "Metodo Adaptativo";
            case Bakery::AlgoritmoOrdenamiento::MERGE_SORT:     return "Metodo Equilibrado";
            case Bakery::AlgoritmoOrdenamiento::QUICK_SORT:     return "Metodo Particionado";
        }
        return "Metodo";
    }

    const char* detalleTecnicoMetodo(Bakery::AlgoritmoOrdenamiento algo)
    {
        switch (algo)
        {
            case Bakery::AlgoritmoOrdenamiento::INSERTION_SORT:
                return "Designar::insertion_sort (InsertionSort)\n"
                       "Complejidad: O(n) en listas casi ordenadas, O(n^2) en peor caso, O(1) memoria.\n"
                       "Ideal cuando la lista diaria ya viene casi ordenada del dia anterior.";
            case Bakery::AlgoritmoOrdenamiento::MERGE_SORT:
                return "Designar::merge_sort (MergeSort)\n"
                       "Complejidad: Theta(n log n) garantizado en todos los casos, estable.\n"
                       "Usa arreglo temporal O(n) y cambia a insertion_sort si el bloque <= QuicksortThreshold (40).";
            case Bakery::AlgoritmoOrdenamiento::QUICK_SORT:
                return "Designar::quicksort (QuickSort)\n"
                       "Complejidad: Theta(n log n) promedio con pivote mediana de tres.\n"
                       "Aplica corte hibrido a insertion_sort para subarreglos <= QuicksortThreshold (40).";
        }
        return "";
    }

    const char* nombreAmigableEscenario(Bakery::EstadoLista est)
    {
        switch (est)
        {
            case Bakery::EstadoLista::ALEATORIO:     return "No Ordenado";
            case Bakery::EstadoLista::CASI_ORDENADO: return "Parcial";
            case Bakery::EstadoLista::ORDENADO:      return "Ordenado";
            case Bakery::EstadoLista::INVERSO:       return "Inverso";
        }
        return "Desconocido";
    }

    // =========================================================================
    // PESTANA 1: PUNTO DE VENTA (POS)
    // =========================================================================

    std::string recortarEspacios(const std::string& texto)
    {
        const size_t inicio = texto.find_first_not_of(" \t\r\n");
        if (inicio == std::string::npos)
        {
            return "";
        }
        const size_t fin = texto.find_last_not_of(" \t\r\n");
        return texto.substr(inicio, fin - inicio + 1);
    }

    std::string aMinusculas(std::string texto)
    {
        for (char& ch : texto)
        {
            if (ch >= 'A' && ch <= 'Z')
            {
                ch = static_cast<char>(ch - 'A' + 'a');
            }
        }
        return texto;
    }

    std::string aMayusculas(std::string texto)
    {
        for (char& ch : texto)
        {
            if (ch >= 'a' && ch <= 'z')
            {
                ch = static_cast<char>(ch - 'a' + 'A');
            }
        }
        return texto;
    }

    bool esFechaValida(int dia, int mes, int anio)
    {
        if (anio < 2000 || anio > 2100 || mes < 1 || mes > 12 || dia < 1)
        {
            return false;
        }
        static const int diasMes[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        int maxDia = diasMes[mes - 1];
        const bool esBisiesto = (anio % 4 == 0 && anio % 100 != 0) || (anio % 400 == 0);
        if (mes == 2 && esBisiesto)
        {
            maxDia = 29;
        }
        return dia <= maxDia;
    }

    void filaDetalleProducto(const char* etiqueta, const std::string& valor)
    {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        if (g_fuentes.pequena != nullptr)
        {
            ImGui::PushFont(g_fuentes.pequena);
        }
        ImGui::TextColored(Paleta::TEXTO_SUAVE, "%s", etiqueta);
        if (g_fuentes.pequena != nullptr)
        {
            ImGui::PopFont();
        }
        ImGui::TableSetColumnIndex(1);
        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PushFont(g_fuentes.pequenaBold);
        }
        ImGui::TextColored(Paleta::TEXTO, "%s", valor.c_str());
        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PopFont();
        }
    }

    void renderPestanaPOS(SistemaPanaderia& sistema,
                          char* skuBusqueda, size_t skuBusquedaTam,
                          bool& busquedaEjecutada)
    {
        static int paginaActual = 0;
        static int unidadesVenta = 1;
        static char consultaPos[128] = "";
        static std::string avisoBusquedaPos;
        static std::string mensajePos;
        static bool exitoPos = true;

        dibujarEncabezadoSeccion(
            "Punto de Venta",
            "Seleccione un producto del catalogo para despachar y actualizar existencias al instante.",
            "##TipPOSHeader",
            "Como usar el Punto de Venta",
            "Busque un pan por nombre o codigo en el catalogo de la izquierda, revise su ficha y stock disponible, "
            "indique la cantidad a vender y presione 'Cobrar Venta' para descontar las unidades automaticamente.",
            "Tabla Hash por Codigo SKU",
            "Las busquedas y validaciones de productos usan Designar::HashMap (SeparateChainingHashTable) "
            "con funcion de dispersion FNV-1a de 64 bits (hashSKU) en complejidad promedio O(1)."
        );
        ImGui::Spacing();

        const Designar::DynArray<ProductoPanaderia*>& productos = sistema.obtenerProductosVendibles();
        const int totalProductos = static_cast<int>(productos.size());

        const std::string qTrim  = recortarEspacios(std::string(consultaPos));
        const std::string qLower = aMinusculas(qTrim);

        std::vector<int> indicesFiltrados;
        indicesFiltrados.reserve(static_cast<size_t>(totalProductos));
        for (int i = 0; i < totalProductos; ++i)
        {
            const ProductoPanaderia* p = productos[static_cast<Designar::nat_t>(i)];
            if (p == nullptr)
            {
                continue;
            }
            if (qLower.empty() ||
                aMinusculas(p->getSKU()).find(qLower) != std::string::npos ||
                aMinusculas(p->getNombre()).find(qLower) != std::string::npos)
            {
                indicesFiltrados.push_back(i);
            }
        }

        const int totalFiltrados = static_cast<int>(indicesFiltrados.size());
        const int POR_PAGINA = 5;
        const int totalPaginas = (totalFiltrados > 0) ? ((totalFiltrados + POR_PAGINA - 1) / POR_PAGINA) : 1;
        paginaActual = std::clamp(paginaActual, 0, totalPaginas - 1);

        const float em = ImGui::GetFontSize();
        const float anchoIzq = (ImGui::GetContentRegionAvail().x - 16.0f) * 0.56f;

        // ---------------------------------------------------------------------
        // TARJETA IZQUIERDA: CATALOGO DE PRODUCTOS
        // ---------------------------------------------------------------------
        comenzarTarjeta("CardPOSCatalogo", ImVec2(anchoIzq, 0.0f));
        if (g_fuentes.subtitulo != nullptr)
        {
            ImGui::PushFont(g_fuentes.subtitulo);
        }
        ImGui::TextColored(Paleta::TEXTO, "Catalogo de Productos");
        if (g_fuentes.subtitulo != nullptr)
        {
            ImGui::PopFont();
        }
        ImGui::SameLine();
        char lblReg[48];
        if (!qTrim.empty())
        {
            std::snprintf(lblReg, sizeof(lblReg), "%d de %d productos", totalFiltrados, totalProductos);
        }
        else
        {
            std::snprintf(lblReg, sizeof(lblReg), "%d registrados", totalProductos);
        }
        dibujarPill(lblReg, Paleta::SUPERFICIE_CODE, Paleta::TEXTO_CODIGO, g_fuentes.pequenaBold);
        ImGui::SameLine();
        iconoAyudaDual("##TipPOSCatalogo",
                       "Lista de Productos Disponibles",
                       "Muestra los panes registrados en paginas de 5 productos. Haga clic en cualquier cabecera de columna "
                       "para ordenar la lista, o seleccione una fila para abrir su ficha a la derecha.",
                       "Indice Paginado + HashMap",
                       "El listado paginado recorre Designar::DynArray<ProductoPanaderia*> de 5 en 5. "
                       "Los codigos exactos se resuelven en O(1) via HashMap y el filtro de nombre recorre el catalogo.");
        ImGui::Spacing();

        comenzarCajaSuave("##BoxBusquedaPOS");
        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PushFont(g_fuentes.pequenaBold);
        }
        ImGui::TextColored(Paleta::TEXTO_SUAVE, "Buscar por codigo o nombre");
        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PopFont();
        }

        bool ejecutarBusqueda = false;
        const bool hayPopupPos = ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
        if (!hayPopupPos && ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_F, false))
        {
            ImGui::SetKeyboardFocusHere();
        }
        ImGui::SetNextItemWidth(std::max(12.0f * em, ImGui::GetContentRegionAvail().x - 13.5f * em));
        if (ImGui::InputTextWithHint("##ConsultaPOS",
                                     "Codigo o nombre (ej. PAN-JAM-001, Canilla)...",
                                     consultaPos, sizeof(consultaPos),
                                     ImGuiInputTextFlags_EnterReturnsTrue))
        {
            ejecutarBusqueda = true;
        }
        ImGui::SameLine();
        if (botonPrimario("Buscar"))
        {
            ejecutarBusqueda = true;
        }
        if (consultaPos[0] != '\0')
        {
            ImGui::SameLine();
            if (botonSecundario("Limpiar"))
            {
                consultaPos[0] = '\0';
                avisoBusquedaPos.clear();
                paginaActual = 0;
            }
        }
        ImGui::SameLine();
        iconoAyudaDual("##TipBuscarO1",
                       "Como buscar productos",
                       "Escriba el codigo exacto (ej. PAN-JAM-001) o parte del nombre del pan y presione Enter o 'Buscar'. "
                       "Tambien puede hacer clic o moverse con el teclado sobre cualquier fila de la tabla.",
                       "Busqueda Hibrida: HashMap O(1) + Filtro por Nombre",
                       "Si ingresa un codigo exacto, consulta Designar::HashMap O(1) usando hashSKU (FNV-1a). "
                       "Si escribe un nombre o coincidencia parcial, filtra el catalogo por codigo o nombre en tiempo real.");
        terminarCajaSuave();

        if (!qTrim.empty() && totalFiltrados > 0)
        {
            avisoBusquedaPos.clear();
        }

        if (ejecutarBusqueda)
        {
            if (qTrim.empty())
            {
                avisoBusquedaPos.clear();
            }
            else
            {
                ProductoPanaderia* exacto = sistema.buscarProductoVendible(qTrim);
                if (exacto == nullptr)
                {
                    exacto = sistema.buscarProducto(aMayusculas(qTrim));
                }

                if (exacto != nullptr)
                {
                    std::snprintf(skuBusqueda, skuBusquedaTam, "%s", exacto->getSKU().c_str());
                    busquedaEjecutada = true;
                    avisoBusquedaPos.clear();
                }
                else if (!indicesFiltrados.empty())
                {
                    const int idxMatch = indicesFiltrados[0];
                    const ProductoPanaderia* primero = productos[static_cast<Designar::nat_t>(idxMatch)];
                    if (primero != nullptr)
                    {
                        std::snprintf(skuBusqueda, skuBusquedaTam, "%s", primero->getSKU().c_str());
                    }
                    paginaActual = 0;
                    busquedaEjecutada = true;
                    avisoBusquedaPos.clear();
                }
                else
                {
                    avisoBusquedaPos = "No se encontro ningun producto que coincida con '" + qTrim + "'.";
                    mensajePos.clear();
                }
            }
        }

        if (!avisoBusquedaPos.empty())
        {
            ImGui::Spacing();
            dibujarBannerEstado(avisoBusquedaPos.c_str(), false);
        }

        ImGui::Spacing();

        if (totalProductos == 0)
        {
            ImGui::TextDisabled("No hay productos registrados en el catalogo.");
        }
        else if (totalFiltrados == 0)
        {
            ImGui::TextColored(Paleta::TEXTO_SUAVE, "No hay productos que coincidan con '%s'.", qTrim.c_str());
        }
        else
        {
            const float altoTabla = std::max(9.5f * em, ImGui::GetContentRegionAvail().y - ImGui::GetFrameHeightWithSpacing() * 1.9f);
            if (ImGui::BeginTable("TablaProductosPaginada", 6,
                                  ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg |
                                  ImGuiTableFlags_NoBordersInBodyUntilResize |
                                  ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY |
                                  ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_Resizable |
                                  ImGuiTableFlags_Sortable,
                                  ImVec2(0.0f, altoTabla)))
            {
                ImGui::TableSetupColumn("#",
                                        ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_PreferSortAscending,
                                        2.2f * em, 0);
                ImGui::TableSetupColumn("CODIGO",
                                        ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortAscending,
                                        7.6f * em, 1);
                ImGui::TableSetupColumn("NOMBRE DEL PRODUCTO",
                                        ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortAscending,
                                        13.0f * em, 2);
                ImGui::TableSetupColumn("STOCK",
                                        ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortDescending,
                                        4.2f * em, 3);
                ImGui::TableSetupColumn("PRECIO",
                                        ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortAscending,
                                        5.2f * em, 4);
                ImGui::TableSetupColumn("RECETA",
                                        ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortDescending,
                                        7.4f * em, 5);
                ImGui::TableHeadersRow();

                ImGuiTableSortSpecs* sortSpecs = ImGui::TableGetSortSpecs();
                if (sortSpecs != nullptr)
                {
                    if (sortSpecs->SpecsDirty)
                    {
                        paginaActual = 0;
                        sortSpecs->SpecsDirty = false;
                    }
                    if (sortSpecs->SpecsCount > 0)
                    {
                        const ImGuiTableColumnSortSpecs& spec = sortSpecs->Specs[0];
                        const bool desc = (spec.SortDirection == ImGuiSortDirection_Descending);
                        const int colId = static_cast<int>(spec.ColumnUserID);
                        std::stable_sort(indicesFiltrados.begin(), indicesFiltrados.end(),
                                         [&](int ia, int ib) {
                            const ProductoPanaderia* pa = productos[static_cast<Designar::nat_t>(ia)];
                            const ProductoPanaderia* pb = productos[static_cast<Designar::nat_t>(ib)];
                            if (pa == nullptr || pb == nullptr)
                            {
                                return (pb == nullptr) && (pa != nullptr);
                            }
                            switch (colId)
                            {
                                case 0:
                                    return desc ? (ia > ib) : (ia < ib);
                                case 1:
                                {
                                    const std::string sa = aMinusculas(pa->getSKU());
                                    const std::string sb = aMinusculas(pb->getSKU());
                                    return desc ? (sa > sb) : (sa < sb);
                                }
                                case 2:
                                {
                                    const std::string na = aMinusculas(pa->getNombre());
                                    const std::string nb = aMinusculas(pb->getNombre());
                                    return desc ? (na > nb) : (na < nb);
                                }
                                case 3:
                                    return desc ? (pa->getStockActual() > pb->getStockActual())
                                                : (pa->getStockActual() < pb->getStockActual());
                                case 4:
                                    return desc ? (pa->getCostoUnitario() > pb->getCostoUnitario())
                                                : (pa->getCostoUnitario() < pb->getCostoUnitario());
                                case 5:
                                {
                                    const int ra = sistema.existeReceta(pa->getSKU()) ? 1 : 0;
                                    const int rb = sistema.existeReceta(pb->getSKU()) ? 1 : 0;
                                    return desc ? (ra > rb) : (ra < rb);
                                }
                                default:
                                    return false;
                            }
                        });
                    }
                }

                paginaActual = std::clamp(paginaActual, 0, totalPaginas - 1);
                const int inicio = paginaActual * POR_PAGINA;
                const int fin = std::min(inicio + POR_PAGINA, totalFiltrados);

                for (int pos = inicio; pos < fin; ++pos)
                {
                    const int idxReal = indicesFiltrados[static_cast<size_t>(pos)];
                    const ProductoPanaderia* p = productos[static_cast<Designar::nat_t>(idxReal)];
                    if (p == nullptr)
                    {
                        continue;
                    }

                    const bool seleccionado = (std::string(skuBusqueda) == p->getSKU());
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);

                    char idSel[32];
                    std::snprintf(idSel, sizeof(idSel), "%d##posrow_%d", idxReal + 1, idxReal);
                    if (ImGui::Selectable(idSel, seleccionado, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap))
                    {
                        std::snprintf(skuBusqueda, skuBusquedaTam, "%s", p->getSKU().c_str());
                        busquedaEjecutada = true;
                        avisoBusquedaPos.clear();
                    }

                    ImGui::TableSetColumnIndex(1);
                    if (g_fuentes.mono != nullptr)
                    {
                        ImGui::PushFont(g_fuentes.mono);
                    }
                    ImGui::TextColored(Paleta::TEXTO_CODIGO, "%s", p->getSKU().c_str());
                    if (g_fuentes.mono != nullptr)
                    {
                        ImGui::PopFont();
                    }

                    ImGui::TableSetColumnIndex(2);
                    ImGui::TextUnformatted(p->getNombre().c_str());

                    ImGui::TableSetColumnIndex(3);
                    ImGui::TextColored(p->requiereReabastecimiento() ? Paleta::ERROR_TEXTO : Paleta::TEXTO,
                                       "%d", p->getStockActual());

                    ImGui::TableSetColumnIndex(4);
                    ImGui::TextColored(Paleta::PRIMARIO, "$%.2f", p->getCostoUnitario());

                    ImGui::TableSetColumnIndex(5);
                    if (sistema.existeReceta(p->getSKU()))
                    {
                        dibujarPill("DISPONIBLE", Paleta::EXITO_FONDO, Paleta::EXITO_TEXTO, g_fuentes.pequenaBold);
                    }
                    else
                    {
                        dibujarPill("PENDIENTE", Paleta::ALERTA_FONDO, Paleta::ALERTA_TEXTO, g_fuentes.pequenaBold);
                    }
                }

                ImGui::EndTable();
            }

            ImGui::Spacing();
            if (!ImGui::GetIO().WantTextInput && !hayPopupPos)
            {
                if (ImGui::IsKeyPressed(ImGuiKey_PageUp, false) && paginaActual > 0)
                {
                    --paginaActual;
                }
                else if (ImGui::IsKeyPressed(ImGuiKey_PageDown, false) && paginaActual + 1 < totalPaginas)
                {
                    ++paginaActual;
                }
            }
            ImGui::BeginDisabled(paginaActual <= 0);
            if (botonSecundario("<< Anterior"))
            {
                --paginaActual;
            }
            ImGui::EndDisabled();

            ImGui::SameLine();
            const int pagInicio = paginaActual * POR_PAGINA + 1;
            const int pagFin = std::min((paginaActual + 1) * POR_PAGINA, totalFiltrados);
            ImGui::TextColored(Paleta::TEXTO_SUAVE,
                               "Pagina %d de %d  \xC2\xB7  %d-%d de %d (%d por pagina)",
                               paginaActual + 1, totalPaginas, pagInicio, pagFin, totalFiltrados, POR_PAGINA);
            ImGui::SameLine();

            ImGui::BeginDisabled(paginaActual + 1 >= totalPaginas);
            if (botonSecundario("Siguiente >>"))
            {
                ++paginaActual;
            }
            ImGui::EndDisabled();
        }
        terminarTarjeta();

        ImGui::SameLine();

        // ---------------------------------------------------------------------
        // COLUMNA DERECHA: FICHA DE PRODUCTO + COBRO EN CAJA
        // ---------------------------------------------------------------------
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Paleta::FONDO_LIENZO);
        ImGui::BeginChild("ColPOSDerecha", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None);

        comenzarTarjeta("CardPOSFicha", ImVec2(0.0f, 0.0f), true);
        if (totalProductos == 0)
        {
            dibujarBannerEstado("No hay productos en el catalogo. Registre uno en '2. Catalogo y Recetas'.", false);
            terminarTarjeta();
            ImGui::EndChild();
            ImGui::PopStyleColor();
            return;
        }

        if (!busquedaEjecutada)
        {
            ImGui::TextColored(Paleta::TEXTO_SUAVE, "Seleccione un producto en el catalogo o busque por su codigo.");
            terminarTarjeta();
            ImGui::EndChild();
            ImGui::PopStyleColor();
            return;
        }

        ProductoPanaderia* prod = sistema.buscarProductoVendible(std::string(skuBusqueda));
        if (prod == nullptr)
        {
            dibujarBannerEstado("No existe un producto registrado con ese codigo.", false,
                                "Busqueda HashMap O(1)",
                                "catalogoProductos.search(sku) devolvio nullptr.",
                                "Producto no encontrado",
                                "Verifique el codigo ingresado o seleccione uno de los productos de la tabla de la izquierda.");
            terminarTarjeta();
            ImGui::EndChild();
            ImGui::PopStyleColor();
            return;
        }

        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PushFont(g_fuentes.pequenaBold);
        }
        ImGui::TextColored(Paleta::PRIMARIO, "FICHA DE PRODUCTO");
        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PopFont();
        }

        if (g_fuentes.subtitulo != nullptr)
        {
            ImGui::PushFont(g_fuentes.subtitulo);
        }
        ImGui::TextColored(Paleta::TEXTO, "%s", prod->getNombre().c_str());
        if (g_fuentes.subtitulo != nullptr)
        {
            ImGui::PopFont();
        }

        ImGui::TextColored(Paleta::TEXTO_SUAVE, "Codigo:");
        ImGui::SameLine();
        dibujarPill(prod->getSKU().c_str(), Paleta::SUPERFICIE_CODE, Paleta::TEXTO_CODIGO, g_fuentes.mono);
        ImGui::SameLine();
        char lblStock[48];
        if (prod->requiereReabastecimiento())
        {
            std::snprintf(lblStock, sizeof(lblStock), "Reabastecer: %d / min %d", prod->getStockActual(), prod->getStockMinimo());
            dibujarPill(lblStock, Paleta::ERROR_FONDO, Paleta::ERROR_TEXTO, g_fuentes.pequenaBold, true);
        }
        else
        {
            std::snprintf(lblStock, sizeof(lblStock), "Stock: %d", prod->getStockActual());
            dibujarPill(lblStock, Paleta::EXITO_FONDO, Paleta::EXITO_TEXTO, g_fuentes.pequenaBold, true);
        }

        ImGui::Spacing();
        comenzarCajaSuave("##CajaEspecificaciones");
        if (ImGui::BeginTable("TablaFichaProducto", 2, ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingStretchProp))
        {
            ImGui::TableSetupColumn("Campo", ImGuiTableColumnFlags_WidthStretch, 0.44f);
            ImGui::TableSetupColumn("Detalle", ImGuiTableColumnFlags_WidthStretch, 0.56f);

            char buf[128];
            filaDetalleProducto("Tipo de Masa", prod->getTipoMasaNombre());
            std::snprintf(buf, sizeof(buf), "%.1f %%", prod->getPorcentajeHidratacion());
            filaDetalleProducto("Hidratacion", buf);
            std::snprintf(buf, sizeof(buf), "%d min a %.1f \xC2\xB0""C",
                          prod->getTiempoFermentacion(), prod->getTemperaturaFermentacion());
            filaDetalleProducto("Fermentacion", buf);
            std::snprintf(buf, sizeof(buf), "%d min a %d \xC2\xB0""C",
                          prod->getTiempoHorneado(), prod->getTemperaturaHorneado());
            filaDetalleProducto("Horneado", buf);
            std::snprintf(buf, sizeof(buf), "%.0f %%", prod->getRendimientoMasa() * 100.0);
            filaDetalleProducto("Rendimiento", buf);
            fecha fv = prod->getFechaVencimiento();
            std::snprintf(buf, sizeof(buf), "%02d/%02d/%04d", fv.dia, fv.mes, fv.anio);
            filaDetalleProducto("Consumir antes de", buf);
            std::snprintf(buf, sizeof(buf), "$ %.2f", prod->getCostoUnitario());
            filaDetalleProducto("Precio Unitario", buf);

            ImGui::EndTable();
        }
        terminarCajaSuave();
        terminarTarjeta();

        ImGui::Spacing();

        // Tarjeta de Cobro en Caja
        comenzarTarjeta("CardPOSCobro", ImVec2(0.0f, 0.0f), true);
        if (g_fuentes.subtitulo != nullptr)
        {
            ImGui::PushFont(g_fuentes.subtitulo);
        }
        ImGui::TextColored(Paleta::TEXTO, "Cobro en Caja");
        if (g_fuentes.subtitulo != nullptr)
        {
            ImGui::PopFont();
        }
        ImGui::SameLine();
        iconoAyudaDual("##TipCobroCaja",
                       "Registro de Cobro en Caja",
                       "Ajuste las unidades con '-' o '+', verifique el monto total y confirme con 'Cobrar Venta'. "
                       "La venta descuenta el stock al instante y queda anotada en el historial de inventario.",
                       "Flujo HashMap -> Kardex AVL + JSON",
                       "Al confirmar, sistema.registrarVentaPOS() valida stock en HashMap O(1), "
                       "descuenta unidades e inserta un movimiento VENTA_POS en KardexInventario (AVLTree O(log n)), "
                       "persistiendo el estado en data/bakery_data.json.");
        ImGui::SameLine();
        ImGui::TextColored(Paleta::TEXTO_SUAVE, "  Venta directa");
        ImGui::Spacing();

        comenzarCajaSuave("##BoxStepperPOS");
        if (unidadesVenta < 1)
        {
            unidadesVenta = 1;
        }
        ImGui::TextColored(Paleta::TEXTO_SUAVE, "Cantidad a vender");
        if (botonSecundario(" - ", ImVec2(2.2f * em, 0.0f)) && unidadesVenta > 1)
        {
            --unidadesVenta;
        }
        ImGui::SameLine();
        ImGui::SetNextItemWidth(5.2f * em);
        ImGui::InputInt("##UnidsPOS", &unidadesVenta, 0, 0);
        unidadesVenta = std::clamp(unidadesVenta, 1, 100000);
        ImGui::SameLine();
        if (botonSecundario(" + ", ImVec2(2.2f * em, 0.0f)) && unidadesVenta < 100000)
        {
            ++unidadesVenta;
        }
        ImGui::SameLine();
        const double totalCobro = static_cast<double>(unidadesVenta) * prod->getCostoUnitario();
        ImGui::TextColored(Paleta::TEXTO_SUAVE, "   Total:");
        ImGui::SameLine();
        if (g_fuentes.kpi != nullptr)
        {
            ImGui::PushFont(g_fuentes.kpi);
        }
        ImGui::TextColored(Paleta::PRIMARIO, "$%.2f", totalCobro);
        if (g_fuentes.kpi != nullptr)
        {
            ImGui::PopFont();
        }
        terminarCajaSuave();

        ImGui::Spacing();
        ImGui::BeginDisabled(prod->getStockActual() <= 0);
        if (botonPrimario("Cobrar Venta", ImVec2(-1.0f, ImGui::GetFrameHeight() * 1.28f)))
        {
            if (sistema.registrarVentaPOS(prod->getSKU(), unidadesVenta))
            {
                sistema.guardarDatosJSON(RUTA_PERSISTENCIA_JSON);
                char msgBuf[192];
                std::snprintf(msgBuf, sizeof(msgBuf),
                              "Venta cobrada: %d x %s = $%.2f | Nuevo stock: %d",
                              unidadesVenta, prod->getNombre().c_str(), totalCobro, prod->getStockActual());
                mensajePos = msgBuf;
                exitoPos = true;
            }
            else
            {
                mensajePos = "Stock insuficiente para vender esa cantidad.";
                exitoPos = false;
            }
        }
        ImGui::EndDisabled();

        if (prod->getStockActual() <= 0)
        {
            ImGui::Spacing();
            dibujarBannerEstado("Sin stock disponible. Produzca un lote en '3. Cocina y Produccion'.", false);
        }

        if (!mensajePos.empty())
        {
            ImGui::Spacing();
            dibujarBannerEstado(mensajePos.c_str(), exitoPos);
        }
        terminarTarjeta();
        ImGui::EndChild();
        ImGui::PopStyleColor();
    }

    // =========================================================================
    // PESTANA 2: CATALOGO DE PRODUCTOS Y RECETAS
    // =========================================================================

    struct BorradorIngrediente
    {
        std::string sku;
        std::string nombre;
        double cantidad;
        std::string unidad;
        bool esSubproducto;
        std::string skuPadre;
        double rendimiento;
    };

    void renderPestanaCatalogoYRecetas(SistemaPanaderia& sistema)
    {
        static char nuevoSku[64] = "";
        static char nuevoNombre[128] = "";
        static int idxMasa = 0;
        static float hidratacion = 58.0f;
        static int tiempoFerm = 120;
        static float tempFerm = 28.0f;
        static int tiempoHorn = 25;
        static int tempHorn = 190;
        static float rendimiento = 0.90f;
        static int stockAct = 25;
        static int stockMin = 10;
        static float costo = 4.50f;
        static int diaVenc = 20;
        static int mesVenc = 11;
        static int anioVenc = 2026;

        static int idxProductoReceta = 0;
        static std::vector<BorradorIngrediente> borradorReceta;
        static char ingSku[64] = "MP-HAR-001";
        static char ingNombre[128] = "Harina Panadera";
        static float ingCantidad = 0.50f;
        static char ingUnidad[16] = "kg";
        static bool ingEsSubproducto = false;
        static float ingRendimiento = 1.0f;
        static int idxPadreReceta = 0;

        static int idxProductoEliminar = 0;
        static std::string mensajeEstado;
        static bool estadoExito = true;

        const char* tiposMasa[] = {
            "Dulce Sobada",
            "Hojaldrada",
            "Madre Acida",
            "Blanda Enriquecida",
            "Crujiente Rustica",
            "Integral"
        };

        const Designar::DynArray<ProductoPanaderia*>& productos = sistema.obtenerProductosVendibles();

        dibujarEncabezadoSeccion(
            "Catalogo de Productos y Recetas",
            "Gestione fichas tecnicas, parametros de fermentacion/horneado y formulacion de ingredientes.",
            "##TipCatalogoHeader",
            "Como usar Catalogo y Recetas",
            "A la izquierda registre nuevos productos o retire los que ya no fabrique. "
            "A la derecha arme la receta de cada producto agregando ingredientes directos o preparaciones previas.",
            "HashMap de Productos + Arbol N-ario de Recetas",
            "Los productos y codigos se indexan en Designar::HashMap (O(1)) con validacion temprana de duplicados. "
            "Cada receta se modela como un arbol jerarquico Designar::MTreeNode<ElementoReceta>."
        );
        ImGui::SameLine();
        char lblActivos[48];
        std::snprintf(lblActivos, sizeof(lblActivos), "%zu Productos Activos", productos.size());
        dibujarPill(lblActivos, Paleta::EXITO_FONDO, Paleta::EXITO_TEXTO, g_fuentes.pequenaBold, true);
        ImGui::Spacing();

        const float em = ImGui::GetFontSize();
        const float anchoIzq = (ImGui::GetContentRegionAvail().x - 16.0f) * 0.45f;

        // ---------------------------------------------------------------------
        // PANEL IZQUIERDO: FICHA TECNICA DE PRODUCTO + BAJA
        // ---------------------------------------------------------------------
        comenzarTarjeta("CardAltaProducto", ImVec2(anchoIzq, 0.0f), false, ImGuiWindowFlags_HorizontalScrollbar);
        if (g_fuentes.subtitulo != nullptr)
        {
            ImGui::PushFont(g_fuentes.subtitulo);
        }
        ImGui::TextColored(Paleta::TEXTO, "1. Ficha Tecnica de Producto");
        if (g_fuentes.subtitulo != nullptr)
        {
            ImGui::PopFont();
        }
        ImGui::SameLine();
        iconoAyudaDual("##TipAltaProd",
                       "Crear un Nuevo Producto",
                       "Asigne un codigo unico (ej. PAN-GOL-001), nombre, tipo de masa, hidratacion, tiempos de horno, "
                       "rendimiento y fecha de vencimiento. Si el codigo ya existe, el sistema avisara antes de guardar.",
                       "Validacion Temprana en HashMap O(1)",
                       "Mientras escribe el codigo, sistema.existeProducto(sku) verifica colisiones en O(1) "
                       "antes de permitir el alta.");
        ImGui::Separator();
        ImGui::Spacing();

        campoTextoAntes("Codigo (ej. PAN-GOL-001)", "##NuevoSkuProd", nuevoSku, sizeof(nuevoSku),
                        std::max(10.0f * em, ImGui::GetContentRegionAvail().x * 0.44f));
        std::string skuStr = recortarEspacios(std::string(nuevoSku));
        bool skuDuplicado = !skuStr.empty() && sistema.existeProducto(skuStr);
        if (skuDuplicado)
        {
            std::string msgDup = "Codigo ya registrado: '" + skuStr + "' (" + sistema.obtenerNombreSKU(skuStr) + ").";
            dibujarBannerEstado(msgDup.c_str(), false);
        }

        ImGui::BeginDisabled(skuDuplicado);
        campoTextoAntes("Nombre del Producto", "##NuevoNomProd", nuevoNombre, sizeof(nuevoNombre),
                        std::max(10.0f * em, ImGui::GetContentRegionAvail().x * 0.52f));
        campoComboAntes("Tipo de Masa", "##NuevoTipoMasa", &idxMasa, tiposMasa, 6,
                        std::max(10.0f * em, ImGui::GetContentRegionAvail().x * 0.56f));

        ImGui::Spacing();
        sliderStitch("##SliderHidratacion", "% Hidratacion", &hidratacion, 30.0f, 90.0f, " %", 1);

        ImGui::Spacing();
        comenzarCajaSuave("##BoxParamTermicos");
        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PushFont(g_fuentes.pequenaBold);
        }
        ImGui::TextColored(Paleta::TEXTO_SUAVE, "Parametros Termicos y de Reposo");
        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PopFont();
        }
        if (ImGui::BeginTable("##GridParamTermicos", 2, ImGuiTableFlags_SizingFixedFit))
        {
            const ImGuiStyle& st = ImGui::GetStyle();
            const float wNum = std::max(
                10.0f * em,
                2.0f * st.FramePadding.x + 3.8f * em + 2.0f * (ImGui::GetFrameHeight() + st.ItemInnerSpacing.x)
            );
            ImGui::TableSetupColumn("Param", ImGuiTableColumnFlags_WidthFixed, 9.0f * em);
            ImGui::TableSetupColumn("Valor", ImGuiTableColumnFlags_WidthStretch);

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::AlignTextToFramePadding();
            ImGui::TextColored(Paleta::TEXTO_SUAVE, "Ferm. (min):");
            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(wNum);
            ImGui::InputInt("##FermMin", &tiempoFerm, 1, 10);
            tiempoFerm = std::clamp(tiempoFerm, 0, 10080);

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::AlignTextToFramePadding();
            ImGui::TextColored(Paleta::TEXTO_SUAVE, "Temp Ferm (\xC2\xB0""C):");
            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(wNum);
            ImGui::InputFloat("##TempFerm", &tempFerm, 0.5f, 2.0f, "%.1f");
            if (!std::isfinite(tempFerm)) tempFerm = 28.0f;
            tempFerm = std::clamp(tempFerm, -20.0f, 60.0f);

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::AlignTextToFramePadding();
            ImGui::TextColored(Paleta::TEXTO_SUAVE, "Horn. (min):");
            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(wNum);
            ImGui::InputInt("##HornMin", &tiempoHorn, 1, 10);
            tiempoHorn = std::clamp(tiempoHorn, 0, 1440);

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::AlignTextToFramePadding();
            ImGui::TextColored(Paleta::TEXTO_SUAVE, "Temp Horn (\xC2\xB0""C):");
            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(wNum);
            ImGui::InputInt("##TempHorn", &tempHorn, 1, 10);
            tempHorn = std::clamp(tempHorn, 0, 400);

            ImGui::EndTable();
        }
        terminarCajaSuave();

        ImGui::Spacing();
        sliderStitch("##SliderRendimiento", "Rendimiento de Masa", &rendimiento, 0.50f, 1.00f, "", 2);
        ImGui::Spacing();
        campoDecimalAntes("Precio ($)", "##PrecioProd", &costo, 9.6f * em, 0.25f, 1.0f, "%.2f");
        if (!std::isfinite(costo)) costo = 0.0f;
        costo = std::clamp(costo, 0.0f, 100000.0f);
        campoEnteroAntes("Stock Inicial", "##StockIniProd", &stockAct, 9.6f * em);
        stockAct = std::clamp(stockAct, 0, 1000000);
        campoEnteroAntes("Stock Min.", "##StockMinProd", &stockMin, 9.6f * em);
        stockMin = std::clamp(stockMin, 0, 1000000);
        etiquetarCampo("Vencimiento (D/M/A)");
        ImGui::SetNextItemWidth(3.2f * em);
        ImGui::InputInt("##DiaVencProd", &diaVenc, 0, 0);
        ImGui::SameLine();
        ImGui::TextUnformatted("/");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(3.2f * em);
        ImGui::InputInt("##MesVencProd", &mesVenc, 0, 0);
        ImGui::SameLine();
        ImGui::TextUnformatted("/");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(4.5f * em);
        ImGui::InputInt("##AnioVencProd", &anioVenc, 0, 0);

        ImGui::Spacing();
        if (botonPrimario("Guardar Producto", ImVec2(ImGui::GetContentRegionAvail().x * 0.64f, 0.0f)))
        {
            std::string nomStr = recortarEspacios(std::string(nuevoNombre));
            if (skuStr.empty() || nomStr.empty())
            {
                mensajeEstado = "Debe ingresar tanto el Codigo como el Nombre del producto.";
                estadoExito = false;
            }
            else if (!esFechaValida(diaVenc, mesVenc, anioVenc))
            {
                mensajeEstado = "Fecha de vencimiento invalida (verifique dia/mes/anio reales).";
                estadoExito = false;
            }
            else
            {
                TipoMasaBase masaElegida = static_cast<TipoMasaBase>(idxMasa);
                ProductoPanaderia* nuevo = new ProductoPanaderia(
                    skuStr, nomStr, masaElegida,
                    static_cast<double>(hidratacion), tiempoFerm, static_cast<double>(tempFerm),
                    tiempoHorn, tempHorn, static_cast<double>(rendimiento),
                    stockAct, stockMin, {diaVenc, mesVenc, anioVenc}, static_cast<double>(costo)
                );

                if (sistema.registrarProducto(nuevo, true))
                {
                    sistema.guardarDatosJSON(RUTA_PERSISTENCIA_JSON);
                    const auto& lista = sistema.obtenerListaProductos();
                    if (!lista.is_empty())
                    {
                        idxProductoReceta = static_cast<int>(lista.size() - 1);
                    }
                    mensajeEstado = "Producto '" + nomStr + "' guardado. Ya puede formular su receta a la derecha.";
                    estadoExito = true;
                    nuevoSku[0] = '\0';
                    nuevoNombre[0] = '\0';
                }
                else
                {
                    delete nuevo;
                    mensajeEstado = "No se pudo registrar el codigo '" + skuStr + "'.";
                    estadoExito = false;
                }
            }
        }
        ImGui::SameLine();
        if (botonSecundario("Limpiar", ImVec2(-1.0f, 0.0f)))
        {
            nuevoSku[0] = '\0';
            nuevoNombre[0] = '\0';
        }
        ImGui::EndDisabled();

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PushFont(g_fuentes.pequenaBold);
        }
        ImGui::TextColored(Paleta::TEXTO_SUAVE, "Retirar Producto del Catalogo");
        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PopFont();
        }
        ImGui::SameLine();
        iconoAyudaDual("##TipBajaProd",
                       "Retirar Producto",
                       "Seleccione el producto en la lista desplegable y presione 'Eliminar' para quitarlo del catalogo "
                       "de ventas y borrar tambien su receta asociada.",
                       "Eliminacion en HashMap O(1)",
                       "sistema.eliminarProducto(sku) y sistema.eliminarReceta(sku) remueven ambas entradas en O(1) promedio.");

        if (productos.is_empty())
        {
            ImGui::TextDisabled("No hay productos registrados para retirar.");
        }
        else
        {
            idxProductoEliminar = std::clamp(idxProductoEliminar, 0, static_cast<int>(productos.size()) - 1);
            ProductoPanaderia* prodDel = productos[static_cast<Designar::nat_t>(idxProductoEliminar)];
            if (prodDel != nullptr)
            {
                char previewDel[192];
                std::snprintf(previewDel, sizeof(previewDel), "[%d] %s - %s",
                              idxProductoEliminar + 1, prodDel->getSKU().c_str(), prodDel->getNombre().c_str());

                ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * 0.68f);
                if (ImGui::BeginCombo("##ProdEliminar", previewDel))
                {
                    for (Designar::nat_t i = 0; i < productos.size(); ++i)
                    {
                        if (productos[i] == nullptr)
                        {
                            continue;
                        }
                        char itemLbl[192];
                        std::snprintf(itemLbl, sizeof(itemLbl), "[%llu] %s - %s",
                                      static_cast<unsigned long long>(i + 1),
                                      productos[i]->getSKU().c_str(), productos[i]->getNombre().c_str());
                        if (ImGui::Selectable(itemLbl, static_cast<int>(i) == idxProductoEliminar))
                        {
                            idxProductoEliminar = static_cast<int>(i);
                        }
                    }
                    ImGui::EndCombo();
                }
                ImGui::SameLine();
                if (botonPeligro("Eliminar", ImVec2(-1.0f, 0.0f)))
                {
                    std::string skuDel = prodDel->getSKU();
                    std::string nomDel = prodDel->getNombre();
                    if (sistema.eliminarProducto(skuDel))
                    {
                        sistema.eliminarReceta(skuDel);
                        sistema.guardarDatosJSON(RUTA_PERSISTENCIA_JSON);
                        mensajeEstado = "Producto retirado: " + nomDel + " (" + skuDel + ").";
                        estadoExito = true;
                        idxProductoEliminar = 0;
                    }
                }
            }
        }
        terminarTarjeta();

        ImGui::SameLine();

        // ---------------------------------------------------------------------
        // PANEL DERECHO: CONSTRUCTOR DE RECETA Y COMPONENTES
        // ---------------------------------------------------------------------
        comenzarTarjeta("CardConstructorRecetas", ImVec2(0.0f, 0.0f), false, ImGuiWindowFlags_HorizontalScrollbar);
        if (g_fuentes.subtitulo != nullptr)
        {
            ImGui::PushFont(g_fuentes.subtitulo);
        }
        ImGui::TextColored(Paleta::TEXTO, "2. Constructor de Receta y Componentes");
        if (g_fuentes.subtitulo != nullptr)
        {
            ImGui::PopFont();
        }
        ImGui::SameLine();
        iconoAyudaDual("##TipConstructorRec",
                       "Como armar una Receta",
                       "Elija el producto destino, agregue ingredientes o preparaciones intermedias (como relleno o prefermento) "
                       "indicando cantidades por cada kilogramo de masa, y pulse 'Guardar Receta en Sistema'.",
                       "Arbol N-ario (Designar::MTreeNode<ElementoReceta>)",
                       "Las preparaciones intermedias crean nodos internos y los ingredientes forman hojas. "
                       "Las proporciones se escalan por rendimiento en el recorrido DFS.");
        ImGui::Separator();
        ImGui::Spacing();

        if (productos.is_empty())
        {
            ImGui::TextDisabled("Registre al menos un producto primero.");
        }
        else
        {
            idxProductoReceta = std::clamp(idxProductoReceta, 0, static_cast<int>(productos.size()) - 1);
            ProductoPanaderia* prodRec = productos[static_cast<Designar::nat_t>(idxProductoReceta)];
            if (prodRec == nullptr)
            {
                terminarTarjeta();
                return;
            }
            char previewRec[192];
            std::snprintf(previewRec, sizeof(previewRec), "[%d] %s - %s (Receta: %s)",
                          idxProductoReceta + 1, prodRec->getSKU().c_str(), prodRec->getNombre().c_str(),
                          sistema.existeReceta(prodRec->getSKU()) ? "Configurada" : "Sin receta");

            if (comenzarComboAntes("Producto Destino", "##ProdDestinoReceta", previewRec,
                                   std::max(10.0f * em, ImGui::GetContentRegionAvail().x * 0.58f)))
            {
                for (Designar::nat_t i = 0; i < productos.size(); ++i)
                {
                    const ProductoPanaderia* p = productos[i];
                    if (p == nullptr)
                    {
                        continue;
                    }
                    char itemLbl[192];
                    std::snprintf(itemLbl, sizeof(itemLbl), "[%llu] %s - %s (%s)",
                                  static_cast<unsigned long long>(i + 1), p->getSKU().c_str(), p->getNombre().c_str(),
                                  sistema.existeReceta(p->getSKU()) ? "Configurada" : "Sin receta");
                    if (ImGui::Selectable(itemLbl, static_cast<int>(i) == idxProductoReceta))
                    {
                        idxProductoReceta = static_cast<int>(i);
                    }
                }
                ImGui::EndCombo();
            }

            ImGui::Spacing();
            if (g_fuentes.pequenaBold != nullptr)
            {
                ImGui::PushFont(g_fuentes.pequenaBold);
            }
            ImGui::TextColored(Paleta::TEXTO_SUAVE, "INSUMOS FRECUENTES DEL OBRADOR (clic para autocompletar):");
            if (g_fuentes.pequenaBold != nullptr)
            {
                ImGui::PopFont();
            }

            struct InsumoRapido { const char* sku; const char* etiqueta; };
            const InsumoRapido insumosRapidos[] = {
                {"MP-HAR-001", "Harina Panadera"},
                {"MP-AGU-001", "Agua / Liquidos"},
                {"MP-LEV-001", "Levadura Fresca"},
                {"MP-AZU-001", "Azucar Blanquilla"},
                {"MP-SAL-001", "Sal Refinada"},
                {"MP-MAR-001", "Margarina con Sal"},
                {"MP-JAM-001", "Jamon Ahumado"}
            };
            for (int k = 0; k < 7; ++k)
            {
                if (k != 0 && k != 4)
                {
                    ImGui::SameLine();
                }
                char chipLbl[64];
                std::snprintf(chipLbl, sizeof(chipLbl), "%s##chip_%d", insumosRapidos[k].etiqueta, k);
                if (botonSecundario(chipLbl))
                {
                    std::snprintf(ingSku, sizeof(ingSku), "%s", insumosRapidos[k].sku);
                    std::snprintf(ingNombre, sizeof(ingNombre), "%s", sistema.obtenerNombreSKU(insumosRapidos[k].sku).c_str());
                }
            }

            ImGui::Spacing();
            comenzarCajaSuave("##BoxAddIng");
            if (campoTextoAntes("Codigo", "##IngSku", ingSku, sizeof(ingSku), 8.8f * em))
            {
                std::string s(ingSku);
                if (sistema.obtenerCatalogoNombresSKU().has(s))
                {
                    std::snprintf(ingNombre, sizeof(ingNombre), "%s", sistema.obtenerNombreSKU(s).c_str());
                }
            }
            ImGui::SameLine();
            campoTextoAntes("Nombre", "##IngNombre", ingNombre, sizeof(ingNombre), 11.5f * em);

            campoDecimalAntes("Cant./kg", "##IngCant", &ingCantidad, 6.2f * em, 0.05f, 0.1f, "%.3f");
            ImGui::SameLine();
            campoTextoAntes("Unid.", "##IngUnid", ingUnidad, sizeof(ingUnidad), 3.6f * em);
            ImGui::SameLine();
            ImGui::Checkbox("Es preparacion intermedia", &ingEsSubproducto);

            if (ingEsSubproducto)
            {
                sliderStitch("##SliderRendPrep", "Rendimiento de Preparacion",
                             &ingRendimiento, 0.50f, 1.00f, "", 2,
                             std::max(14.0f * em, ImGui::GetContentRegionAvail().x * 0.62f));
            }
            else
            {
                std::vector<std::string> labelsPadres;
                labelsPadres.push_back("Receta principal (" + prodRec->getNombre() + ")");
                for (const auto& b : borradorReceta)
                {
                    if (b.esSubproducto)
                    {
                        labelsPadres.push_back(b.nombre + " (" + b.sku + ")");
                    }
                }
                if (idxPadreReceta >= static_cast<int>(labelsPadres.size()))
                {
                    idxPadreReceta = 0;
                }
                if (comenzarComboAntes("Pertenece a", "##PadreReceta",
                                       labelsPadres[static_cast<size_t>(idxPadreReceta)].c_str(),
                                       std::max(10.0f * em, ImGui::GetContentRegionAvail().x * 0.44f)))
                {
                    for (size_t pIdx = 0; pIdx < labelsPadres.size(); ++pIdx)
                    {
                        if (ImGui::Selectable(labelsPadres[pIdx].c_str(), static_cast<int>(pIdx) == idxPadreReceta))
                        {
                            idxPadreReceta = static_cast<int>(pIdx);
                        }
                    }
                    ImGui::EndCombo();
                }
                ImGui::SameLine();
            }

            if (botonPrimario("+ Agregar a Receta"))
            {
                std::string sSku  = recortarEspacios(std::string(ingSku));
                std::string sNom  = recortarEspacios(std::string(ingNombre));
                std::string sUnid = recortarEspacios(std::string(ingUnidad));

                if (sSku.empty())
                {
                    mensajeEstado = "Ingrese un codigo valido para el componente.";
                    estadoExito = false;
                }
                else if (sSku == prodRec->getSKU())
                {
                    mensajeEstado = "Un componente no puede tener el mismo codigo que el producto principal.";
                    estadoExito = false;
                }
                else if (!std::isfinite(ingCantidad) || ingCantidad <= 0.0f)
                {
                    mensajeEstado = "La cantidad del componente debe ser mayor que cero.";
                    estadoExito = false;
                }
                else
                {
                    std::string padreSku = "";
                    if (!ingEsSubproducto && idxPadreReceta > 0)
                    {
                        int contSub = 0;
                        for (const auto& b : borradorReceta)
                        {
                            if (b.esSubproducto)
                            {
                                ++contSub;
                                if (contSub == idxPadreReceta)
                                {
                                    padreSku = b.sku;
                                    break;
                                }
                            }
                        }
                    }
                    borradorReceta.push_back({
                        sSku,
                        sNom.empty() ? sistema.obtenerNombreSKU(sSku) : sNom,
                        static_cast<double>(ingCantidad),
                        sUnid.empty() ? "kg" : sUnid,
                        ingEsSubproducto,
                        padreSku,
                        ingEsSubproducto ? static_cast<double>(ingRendimiento) : 1.0
                    });
                    mensajeEstado = "Componente agregado al borrador.";
                    estadoExito = true;
                }
            }
            terminarCajaSuave();

            ImGui::Spacing();
            const float altoBorrador = std::max(8.5f * em, ImGui::GetContentRegionAvail().y - (mensajeEstado.empty() ? 3.2f * em : 6.0f * em));
            if (ImGui::BeginTable("TablaBorradorReceta", 6,
                                  ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg |
                                  ImGuiTableFlags_NoBordersInBodyUntilResize |
                                  ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY |
                                  ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_Resizable,
                                  ImVec2(0.0f, altoBorrador)))
            {
                ImGui::TableSetupColumn("CODIGO", ImGuiTableColumnFlags_WidthFixed, 7.2f * em);
                ImGui::TableSetupColumn("INGREDIENTE / INSUMO", ImGuiTableColumnFlags_WidthFixed, 12.0f * em);
                ImGui::TableSetupColumn("CANT. BASE", ImGuiTableColumnFlags_WidthFixed, 5.8f * em);
                ImGui::TableSetupColumn("JERARQUIA", ImGuiTableColumnFlags_WidthFixed, 6.2f * em);
                ImGui::TableSetupColumn("PERTENECE A", ImGuiTableColumnFlags_WidthFixed, 7.2f * em);
                ImGui::TableSetupColumn("ACCION", ImGuiTableColumnFlags_WidthFixed, 4.6f * em);
                ImGui::TableHeadersRow();

                int idxQuitar = -1;
                for (size_t i = 0; i < borradorReceta.size(); ++i)
                {
                    const auto& b = borradorReceta[i];
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    if (g_fuentes.mono != nullptr)
                    {
                        ImGui::PushFont(g_fuentes.mono);
                    }
                    ImGui::TextColored(Paleta::TEXTO_CODIGO, "%s", b.sku.c_str());
                    if (g_fuentes.mono != nullptr)
                    {
                        ImGui::PopFont();
                    }

                    ImGui::TableSetColumnIndex(1);
                    ImGui::TextUnformatted(b.nombre.c_str());

                    ImGui::TableSetColumnIndex(2);
                    ImGui::Text("%.3f %s", b.cantidad, b.unidad.c_str());

                    ImGui::TableSetColumnIndex(3);
                    if (b.esSubproducto)
                    {
                        dibujarPill("Sub-receta", Paleta::ALERTA_FONDO, Paleta::ALERTA_TEXTO, g_fuentes.pequenaBold);
                    }
                    else
                    {
                        dibujarPill("Directo", Paleta::EXITO_FONDO, Paleta::EXITO_TEXTO, g_fuentes.pequenaBold);
                    }

                    ImGui::TableSetColumnIndex(4);
                    ImGui::TextUnformatted(b.skuPadre.empty() ? "Principal" : b.skuPadre.c_str());

                    ImGui::TableSetColumnIndex(5);
                    char btnDel[32];
                    std::snprintf(btnDel, sizeof(btnDel), "Quitar##b_%zu", i);
                    if (botonSecundario(btnDel))
                    {
                        idxQuitar = static_cast<int>(i);
                    }
                }
                if (idxQuitar >= 0)
                {
                    borradorReceta.erase(borradorReceta.begin() + idxQuitar);
                }

                ImGui::EndTable();
            }

            ImGui::Spacing();
            ImGui::BeginDisabled(borradorReceta.empty());
            if (botonPrimario("Guardar Receta en Sistema"))
            {
                ProductoPanaderia* prodDest = productos[static_cast<Designar::nat_t>(idxProductoReceta)];
                Receta* nuevaReceta = new Receta(*prodDest);
                NodoReceta* raiz = nuevaReceta->getRaiz();

                for (const auto& b : borradorReceta)
                {
                    if (!b.nombre.empty())
                    {
                        sistema.registrarNombreSKU(b.sku, b.nombre);
                    }
                    if (b.esSubproducto || b.skuPadre.empty())
                    {
                        nuevaReceta->agregarElemento(raiz, ElementoReceta(b.sku, b.cantidad, b.unidad, b.rendimiento));
                    }
                }
                for (const auto& b : borradorReceta)
                {
                    if (!b.esSubproducto && !b.skuPadre.empty())
                    {
                        NodoReceta* padre = nuevaReceta->buscarElemento(b.skuPadre);
                        nuevaReceta->agregarElemento(padre != nullptr ? padre : raiz,
                                                     ElementoReceta(b.sku, b.cantidad, b.unidad));
                    }
                }

                if (sistema.existeReceta(prodDest->getSKU()))
                {
                    sistema.eliminarReceta(prodDest->getSKU());
                }
                if (sistema.registrarReceta(nuevaReceta, true))
                {
                    sistema.guardarDatosJSON(RUTA_PERSISTENCIA_JSON);
                    mensajeEstado = "Receta guardada para '" + prodDest->getNombre() + "'.";
                    estadoExito = true;
                    borradorReceta.clear();
                    idxPadreReceta = 0;
                }
                else
                {
                    delete nuevaReceta;
                    mensajeEstado = "Error al registrar la receta.";
                    estadoExito = false;
                }
            }
            ImGui::EndDisabled();
            ImGui::SameLine();
            if (botonSecundario("Limpiar Borrador"))
            {
                borradorReceta.clear();
                idxPadreReceta = 0;
            }
        }

        if (!mensajeEstado.empty())
        {
            ImGui::Spacing();
            dibujarBannerEstado(mensajeEstado.c_str(), estadoExito);
        }
        terminarTarjeta();
    }

    // =========================================================================
    // PESTANA 3: COCINA Y PRODUCCION
    // =========================================================================

    void renderNodoArbolReceta(const SistemaPanaderia& sistema, NodoReceta* nodo, bool esRaiz)
    {
        if (nodo == nullptr)
        {
            return;
        }

        const ElementoReceta& elem = nodo->get_key();
        std::string nombreItem = sistema.obtenerNombreSKU(elem.getCodigoSKU());
        char etiqueta[256];

        if (esRaiz)
        {
            std::snprintf(etiqueta, sizeof(etiqueta),
                          "[Producto] %s (%s)  |  Base: %.2f %s  |  Rendimiento: %.0f%%",
                          nombreItem.c_str(), elem.getCodigoSKU().c_str(),
                          elem.getCantidad(), elem.getUnidadMedida().c_str(),
                          elem.getFactorRendimiento() * 100.0);
        }
        else if (nodo->is_leaf())
        {
            std::snprintf(etiqueta, sizeof(etiqueta),
                          "[Insumo] %s (%s)  |  Proporcion: %.3f %s",
                          nombreItem.c_str(), elem.getCodigoSKU().c_str(),
                          elem.getCantidad(), elem.getUnidadMedida().c_str());
        }
        else
        {
            std::snprintf(etiqueta, sizeof(etiqueta),
                          "[Preparacion] %s (%s)  |  Proporcion: %.2f %s",
                          nombreItem.c_str(), elem.getCodigoSKU().c_str(),
                          elem.getCantidad(), elem.getUnidadMedida().c_str());
        }

        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_DefaultOpen;
        if (nodo->is_leaf())
        {
            flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
            ImGui::TreeNodeEx(nodo, flags, "%s", etiqueta);
            return;
        }

        if (g_fuentes.cuerpoBold != nullptr)
        {
            ImGui::PushFont(g_fuentes.cuerpoBold);
        }
        const bool abierto = ImGui::TreeNodeEx(nodo, flags, "%s", etiqueta);
        if (g_fuentes.cuerpoBold != nullptr)
        {
            ImGui::PopFont();
        }
        if (abierto)
        {
            for (NodoReceta::ChildrenIterator it = NodoReceta::ChildrenIterator(*nodo);
                 it.has_current(); it.next())
            {
                renderNodoArbolReceta(sistema, it.get_current(), false);
            }
            ImGui::TreePop();
        }
    }

    void renderPestanaCocina(SistemaPanaderia& sistema)
    {
        static char skuReceta[64] = "PAN-JAM-001";
        static float cantidadKg = 10.0f;
        static Designar::DynArray<ElementoReceta> insumosResultantes;
        static std::string ultimoSkuCalculado;
        static double ultimaCantidadCalculada = 0.0;
        static bool pedidoProcesado = false;
        static bool ultimoExito = false;
        static std::string mensajeOrden;

        dibujarEncabezadoSeccion(
            "Cocina y Orden de Produccion",
            "Calcule las materias primas exactas segun el peso del lote y confirme el envio al obrador.",
            "##TipCocinaHeader",
            "Como usar Cocina y Produccion",
            "Seleccione el producto y los kilogramos del lote para calcular los ingredientes exactos ya ajustados "
            "por merma de horneado. Pulse 'Confirmar Orden de Produccion' para enviar a cocina y abrir un lote.",
            "Flujo Hash O(1) -> Explosion DFS MTreeNode O(n) -> Kardex AVL + Lote SLList",
            "Localiza la receta en HashMap O(1), ejecuta un recorrido en profundidad (DFS) sobre Designar::MTreeNode "
            "ajustando por rendimiento de masa, y al confirmar registra egresos en AVLTree y un lote en SLList."
        );
        ImGui::Spacing();

        const float em = ImGui::GetFontSize();
        const Designar::DynArray<ProductoPanaderia*>& productos = sistema.obtenerProductosVendibles();

        comenzarTarjeta("CardCocinaControles", ImVec2(0.0f, 0.0f), true);
        if (!productos.is_empty())
        {
            std::string previewProd = std::string(skuReceta) + " - " + sistema.obtenerNombreSKU(skuReceta);
            if (comenzarComboAntes("Producto", "##ProdCocina", previewProd.c_str(),
                                   std::min(20.0f * em, ImGui::GetContentRegionAvail().x * 0.28f)))
            {
                for (Designar::nat_t i = 0; i < productos.size(); ++i)
                {
                    const ProductoPanaderia* p = productos[i];
                    if (p == nullptr)
                    {
                        continue;
                    }
                    char itemLbl[192];
                    std::snprintf(itemLbl, sizeof(itemLbl), "[%llu] %s - %s (%s)",
                                  static_cast<unsigned long long>(i + 1), p->getSKU().c_str(), p->getNombre().c_str(),
                                  sistema.existeReceta(p->getSKU()) ? "Con receta" : "Sin receta");
                    if (ImGui::Selectable(itemLbl, std::string(skuReceta) == p->getSKU()))
                    {
                        std::snprintf(skuReceta, sizeof(skuReceta), "%s", p->getSKU().c_str());
                        pedidoProcesado = false;
                    }
                }
                ImGui::EndCombo();
            }
            ImGui::SameLine();
        }

        const bool calcularPorEnter = campoTextoAntes(
            "Codigo", "##CodCocina", skuReceta, sizeof(skuReceta), 7.8f * em, ImGuiInputTextFlags_EnterReturnsTrue
        );
        ImGui::SameLine();
        campoDecimalAntes("Lote (kg)", "##LoteKgCocina", &cantidadKg, 6.2f * em, 1.0f, 5.0f, "%.2f");
        if (!std::isfinite(cantidadKg))
        {
            cantidadKg = 1.0f;
        }
        cantidadKg = std::clamp(cantidadKg, 0.1f, 10000.0f);

        ImGui::SameLine();
        if (botonSecundario("Calcular Insumos") || calcularPorEnter || !pedidoProcesado)
        {
            insumosResultantes = Designar::DynArray<ElementoReceta>();
            ultimoSkuCalculado = recortarEspacios(std::string(skuReceta));
            ultimaCantidadCalculada = static_cast<double>(cantidadKg);

            if (!ultimoSkuCalculado.empty() && sistema.esInsumoOculto(ultimoSkuCalculado))
            {
                ultimoSkuCalculado.clear(); // Rechazar insumos MP-*
            }

            Receta* rec = ultimoSkuCalculado.empty() ? nullptr : sistema.buscarReceta(ultimoSkuCalculado);
            if (rec != nullptr)
            {
                rec->calcularMateriasPrimas(ultimaCantidadCalculada, insumosResultantes);
                ultimoExito = true;
            }
            else
            {
                ultimoExito = false;
            }
            pedidoProcesado = true;
        }

        ImGui::SameLine();
        if (botonPrimario("Confirmar Orden de Produccion"))
        {
            insumosResultantes = Designar::DynArray<ElementoReceta>();
            ultimoSkuCalculado = recortarEspacios(std::string(skuReceta));
            ultimaCantidadCalculada = static_cast<double>(cantidadKg);
            ultimoExito = !ultimoSkuCalculado.empty() && sistema.procesarPedidoProduccion(
                ultimoSkuCalculado, ultimaCantidadCalculada, insumosResultantes
            );
            pedidoProcesado = true;

            if (ultimoExito)
            {
                ProductoPanaderia* prod = sistema.buscarProducto(ultimoSkuCalculado);
                int unids = static_cast<int>(std::llround(ultimaCantidadCalculada));
                if (unids < 1)
                {
                    unids = 1;
                }
                if (prod != nullptr)
                {
                    prod->aumentarStock(unids);
                }

                fecha hoy = obtenerFechaActual();
                char codLote[48];
                std::snprintf(codLote, sizeof(codLote), "LOT-%04d%02d%02d-%03zu",
                              hoy.anio, hoy.mes, hoy.dia, sistema.getLotes().size() + 1);
                LoteProduccion lote(codLote, ultimoSkuCalculado, ultimaCantidadCalculada, hoy);
                lote.registrarEvento("Orden de Produccion",
                                     "Desglose de receta y salida de insumos desde inventario",
                                     "Cocina / Obrador", hoy);
                sistema.registrarLote(lote);
                sistema.guardarDatosJSON(RUTA_PERSISTENCIA_JSON);

                mensajeOrden = "Orden confirmada: " + std::to_string(insumosResultantes.size()) +
                               " insumos descontados de inventario | Lote creado: " + std::string(codLote);
            }
            else
            {
                mensajeOrden.clear();
            }
        }
        ImGui::SameLine();
        iconoAyudaDual("##TipConfirmarCocina",
                       "Confirmar Orden al Obrador",
                       "Al confirmar: se descuentan las materias primas en el historial de inventario, aumenta el stock "
                       "del producto terminado y se crea un nuevo lote para registrar su trazabilidad.",
                       "Orquestacion Multi-Estructura",
                       "sistema.procesarPedidoProduccion() ejecuta DFS sobre MTreeNode, genera MovimientoKardex "
                       "en AVLTree, incrementa stock en HashMap y registra un LoteProduccion en SLList.");

        if (!mensajeOrden.empty())
        {
            ImGui::Spacing();
            dibujarBannerEstado(mensajeOrden.c_str(), true);
        }
        terminarTarjeta();

        ImGui::Spacing();

        if (!ultimoExito)
        {
            std::string msgErr = ultimoSkuCalculado.empty()
                ? "Ingrese o seleccione un codigo de producto valido."
                : "No existe una receta configurada para '" + ultimoSkuCalculado +
                  "'. Puede crearla en la pestana '2. Catalogo y Recetas'.";
            dibujarBannerEstado(msgErr.c_str(), false);
            return;
        }

        Receta* recetaActiva = sistema.buscarReceta(ultimoSkuCalculado);
        ProductoPanaderia* prodActivo = sistema.buscarProducto(ultimoSkuCalculado);

        const float anchoIzq = (ImGui::GetContentRegionAvail().x - 16.0f) * 0.46f;

        // Tarjeta izquierda: Estructura de preparacion
        comenzarTarjeta("CardCocinaArbol", ImVec2(anchoIzq, 0.0f), false, ImGuiWindowFlags_HorizontalScrollbar);
        if (g_fuentes.subtitulo != nullptr)
        {
            ImGui::PushFont(g_fuentes.subtitulo);
        }
        ImGui::TextColored(Paleta::TEXTO, "Desglose de la Receta");
        if (g_fuentes.subtitulo != nullptr)
        {
            ImGui::PopFont();
        }
        ImGui::SameLine();
        iconoAyudaDual("##TipArbolReceta",
                       "Estructura de la Receta",
                       "Muestra paso a paso como se compone el producto: desde la receta principal hasta las preparaciones "
                       "intermedias y sus ingredientes basicos con sus proporciones por kilo.",
                       "Arbol General Designar::MTreeNode",
                       "Visualizacion recursiva de nodo raiz (producto), nodos intermedios (sub-recetas) y hojas (insumos).");
        ImGui::Separator();
        ImGui::Spacing();

        if (recetaActiva != nullptr && recetaActiva->getRaiz() != nullptr)
        {
            renderNodoArbolReceta(sistema, recetaActiva->getRaiz(), true);
        }
        terminarTarjeta();

        ImGui::SameLine();

        // Tarjeta derecha: Lista consolidada de insumos
        comenzarTarjeta("CardCocinaInsumos", ImVec2(0.0f, 0.0f));
        if (g_fuentes.subtitulo != nullptr)
        {
            ImGui::PushFont(g_fuentes.subtitulo);
        }
        ImGui::TextColored(Paleta::TEXTO, "Lista Consolidada de Insumos para Obrador");
        if (g_fuentes.subtitulo != nullptr)
        {
            ImGui::PopFont();
        }
        ImGui::SameLine();
        iconoAyudaDual("##TipInsumosDFS",
                       "Lista Total para Pesaje",
                       "Suma todos los ingredientes necesarios para el lote solicitado (agrupando ingredientes repetidos entre "
                       "masa y relleno) y compensa automaticamente la merma de coccion.",
                       "Consolidacion DFS + Resolucion de Nombres O(1)",
                       "Recorrido en profundidad (DFS) acumula ingredientes repetidos y resuelve cada nombre "
                       "desde catalogoNombresSKU (HashMap) en O(1).");
        ImGui::Spacing();

        comenzarCajaSuave("##BoxResumenCocina");
        if (prodActivo != nullptr)
        {
            ImGui::TextColored(Paleta::TEXTO, "Producto: %s (%s)", prodActivo->getNombre().c_str(), prodActivo->getSKU().c_str());
            ImGui::TextColored(Paleta::TEXTO_SUAVE, "Rendimiento: %.0f %%  |  Lote solicitado: %.2f kg  |  Stock actual: %d",
                               prodActivo->getRendimientoMasa() * 100.0, ultimaCantidadCalculada, prodActivo->getStockActual());
        }
        else
        {
            ImGui::TextColored(Paleta::TEXTO, "Producto: %s (%s)  |  Lote: %.2f kg",
                               sistema.obtenerNombreSKU(ultimoSkuCalculado).c_str(),
                               ultimoSkuCalculado.c_str(), ultimaCantidadCalculada);
        }
        terminarCajaSuave();

        ImGui::Spacing();
        const float altoTablaCocina = std::max(8.0f * em, ImGui::GetContentRegionAvail().y - 2.6f * em);
        if (ImGui::BeginTable("TablaInsumosCocina", 5,
                              ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_NoBordersInBodyUntilResize |
                              ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY |
                              ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_Resizable,
                              ImVec2(0.0f, altoTablaCocina)))
        {
            ImGui::TableSetupColumn("#", ImGuiTableColumnFlags_WidthFixed, 2.2f * em);
            ImGui::TableSetupColumn("CODIGO", ImGuiTableColumnFlags_WidthFixed, 7.6f * em);
            ImGui::TableSetupColumn("INSUMO", ImGuiTableColumnFlags_WidthFixed, 14.0f * em);
            ImGui::TableSetupColumn("CANTIDAD", ImGuiTableColumnFlags_WidthFixed, 6.2f * em);
            ImGui::TableSetupColumn("UNIDAD", ImGuiTableColumnFlags_WidthFixed, 4.4f * em);
            ImGui::TableHeadersRow();

            for (Designar::nat_t i = 0; i < insumosResultantes.size(); ++i)
            {
                const ElementoReceta& item = insumosResultantes[i];
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::Text("%llu", static_cast<unsigned long long>(i + 1));

                ImGui::TableSetColumnIndex(1);
                if (g_fuentes.mono != nullptr)
                {
                    ImGui::PushFont(g_fuentes.mono);
                }
                ImGui::TextColored(Paleta::TEXTO_CODIGO, "%s", item.getCodigoSKU().c_str());
                if (g_fuentes.mono != nullptr)
                {
                    ImGui::PopFont();
                }

                ImGui::TableSetColumnIndex(2);
                ImGui::TextUnformatted(sistema.obtenerNombreSKU(item.getCodigoSKU()).c_str());

                ImGui::TableSetColumnIndex(3);
                ImGui::TextColored(Paleta::PRIMARIO, "%.4f", item.getCantidad());

                ImGui::TableSetColumnIndex(4);
                ImGui::TextUnformatted(item.getUnidadMedida().c_str());
            }

            ImGui::EndTable();
        }

        ImGui::Spacing();
        char lblTotalIns[64];
        std::snprintf(lblTotalIns, sizeof(lblTotalIns), "Total de insumos elementales a pesar: %zu", insumosResultantes.size());
        dibujarPill(lblTotalIns, Paleta::EXITO_FONDO, Paleta::EXITO_TEXTO, g_fuentes.pequenaBold, true);
        terminarTarjeta();
    }

    // =========================================================================
    // PESTANA 4: LOTES Y PERECEDEROS
    // =========================================================================

    void renderPestanaTrazabilidadYPerecederos(SistemaPanaderia& sistema)
    {
        static int idxLoteSeleccionado = 0;
        static char etapaInput[64] = "";
        static char descInput[160] = "";
        static char respInput[64] = "";
        static std::string msgLote;
        static bool exitoLote = true;
        static Designar::DynArray<ProductoPanaderia> historialDespachosFefo;

        static char skuPer[64] = "";
        static char nomPer[128] = "";
        static int stockPer = 20;
        static int diaPer = 28;
        static int mesPer = 11;
        static int anioPer = 2026;
        static float costoPer = 3.00f;
        static std::string msgPer;
        static bool exitoPer = true;

        Designar::DynArray<LoteProduccion>& lotes = sistema.getLotes();

        dibujarEncabezadoSeccion(
            "Trazabilidad de Lotes y Control de Vencimientos",
            "Auditoria cronologica de horneadas activas y rotacion prioritaria de insumos por fecha de vencimiento.",
            "##TipLotesPerHeader",
            "Como usar Lotes y Perecederos",
            "En la izquierda anote las etapas de cada lote (amasado, fermentacion, horneado). "
            "En la derecha controle los insumos perecederos para usar primero los que vencen antes.",
            "Lista Enlazada (SLList) + Monticulo Min-Heap FEFO (DynHeap)",
            "Cada lote registra eventos en una Designar::SLList (insercion O(1)). "
            "Los insumos perecederos se gestionan en Designar::DynHeap (Min-Heap) bajo politica FEFO "
            "(First Expired, First Out): consulta top() en O(1) y extraccion en O(log n)."
        );
        ImGui::SameLine();
        char lblResumenCab[64];
        std::snprintf(lblResumenCab, sizeof(lblResumenCab), "%zu Lotes  \xC2\xB7  %zu Insumos en Control",
                      lotes.size(), sistema.totalPerecederos());
        dibujarPill(lblResumenCab, Paleta::SUPERFICIE_CODE, Paleta::TEXTO_CODIGO, g_fuentes.pequenaBold, true);
        ImGui::Spacing();

        const float em = ImGui::GetFontSize();
        const float anchoIzq = (ImGui::GetContentRegionAvail().x - 16.0f) * 0.50f;

        // ---------------------------------------------------------------------
        // TARJETA IZQUIERDA: TRAZABILIDAD Y BITACORA DE LOTES
        // ---------------------------------------------------------------------
        comenzarTarjeta("CardTrazabilidad", ImVec2(anchoIzq, 0.0f), false, ImGuiWindowFlags_HorizontalScrollbar);
        if (g_fuentes.subtitulo != nullptr)
        {
            ImGui::PushFont(g_fuentes.subtitulo);
        }
        ImGui::TextColored(Paleta::TEXTO, "Trazabilidad y Bitacora de Lotes");
        if (g_fuentes.subtitulo != nullptr)
        {
            ImGui::PopFont();
        }
        ImGui::SameLine();
        iconoAyudaDual("##TipSLList",
                       "Bitacora del Lote",
                       "Elija un lote activo y registre cada etapa de elaboracion (ej. Horneado, Control de Calidad) "
                       "junto con el responsable para mantener la trazabilidad sanitaria en orden cronologico.",
                       "Designar::SLList<EventoTrazabilidad>",
                       "Los eventos de auditoria se anexan al final de una lista simplemente enlazada en tiempo O(1).");
        ImGui::Separator();
        ImGui::Spacing();

        if (lotes.is_empty())
        {
            ImGui::TextDisabled("No hay lotes registrados todavia.");
        }
        else
        {
            idxLoteSeleccionado = std::clamp(idxLoteSeleccionado, 0, static_cast<int>(lotes.size()) - 1);
            LoteProduccion& lote = lotes[static_cast<Designar::nat_t>(idxLoteSeleccionado)];
            std::string nomProdLote = sistema.obtenerNombreSKU(lote.getCodigoSKU());

            char previewLote[192];
            std::snprintf(previewLote, sizeof(previewLote), "[%d] %s | %s (%s)",
                          idxLoteSeleccionado + 1, lote.getCodigoLote().c_str(),
                          nomProdLote.c_str(), lote.getCodigoSKU().c_str());

            if (comenzarComboAntes("Lote Activo", "##LoteActivo", previewLote,
                                   std::max(10.0f * em, ImGui::GetContentRegionAvail().x * 0.72f)))
            {
                for (Designar::nat_t i = 0; i < lotes.size(); ++i)
                {
                    const LoteProduccion& l = lotes[i];
                    char itemLbl[192];
                    std::snprintf(itemLbl, sizeof(itemLbl), "[%llu] %s | %s (%s)",
                                  static_cast<unsigned long long>(i + 1), l.getCodigoLote().c_str(),
                                  sistema.obtenerNombreSKU(l.getCodigoSKU()).c_str(), l.getCodigoSKU().c_str());
                    if (ImGui::Selectable(itemLbl, static_cast<int>(i) == idxLoteSeleccionado))
                    {
                        idxLoteSeleccionado = static_cast<int>(i);
                    }
                }
                ImGui::EndCombo();
            }

            LoteProduccion& loteAct = lotes[static_cast<Designar::nat_t>(idxLoteSeleccionado)];
            ImGui::Spacing();
            comenzarCajaSuave("##BoxResumenLote");
            if (ImGui::BeginTable("GridResumenLote", 3, ImGuiTableFlags_SizingStretchSame))
            {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::TextColored(Paleta::TEXTO_SUAVE, "Producto");
                ImGui::TextColored(Paleta::TEXTO, "%s", sistema.obtenerNombreSKU(loteAct.getCodigoSKU()).c_str());
                ImGui::TableSetColumnIndex(1);
                ImGui::TextColored(Paleta::TEXTO_SUAVE, "Cantidad Producida");
                ImGui::TextColored(Paleta::PRIMARIO, "%.1f kg", loteAct.getCantidadPlanificada());
                ImGui::TableSetColumnIndex(2);
                ImGui::TextColored(Paleta::TEXTO_SUAVE, "Etapas Auditadas");
                ImGui::TextColored(Paleta::TEXTO, "%zu fases", loteAct.getNumeroEventos());
                ImGui::EndTable();
            }
            terminarCajaSuave();

            ImGui::Spacing();
            if (g_fuentes.pequenaBold != nullptr)
            {
                ImGui::PushFont(g_fuentes.pequenaBold);
            }
            ImGui::TextColored(Paleta::TEXTO_SUAVE, "LINEA DE TIEMPO DEL LOTE");
            if (g_fuentes.pequenaBold != nullptr)
            {
                ImGui::PopFont();
            }

            const float altoTablaLotes = std::max(8.5f * em, ImGui::GetContentRegionAvail().y - 10.2f * em);
            if (ImGui::BeginTable("TablaTrazabilidad", 4,
                                  ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg |
                                  ImGuiTableFlags_NoBordersInBodyUntilResize |
                                  ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY |
                                  ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_Resizable,
                                  ImVec2(0.0f, altoTablaLotes)))
            {
                ImGui::TableSetupColumn("FECHA", ImGuiTableColumnFlags_WidthFixed, 6.4f * em);
                ImGui::TableSetupColumn("ETAPA", ImGuiTableColumnFlags_WidthFixed, 8.6f * em);
                ImGui::TableSetupColumn("DETALLE OPERATIVO", ImGuiTableColumnFlags_WidthFixed, 17.5f * em);
                ImGui::TableSetupColumn("RESPONSABLE", ImGuiTableColumnFlags_WidthFixed, 9.6f * em);
                ImGui::TableHeadersRow();

                for (const auto& ev : loteAct.getEventos())
                {
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("%02d/%02d/%04d", ev.fechaEvento.dia, ev.fechaEvento.mes, ev.fechaEvento.anio);

                    ImGui::TableSetColumnIndex(1);
                    dibujarPill(ev.etapa.c_str(), Paleta::SUPERFICIE_CODE, Paleta::TEXTO_CODIGO, g_fuentes.pequenaBold);

                    ImGui::TableSetColumnIndex(2);
                    ImGui::TextWrapped("%s", ev.descripcion.c_str());

                    ImGui::TableSetColumnIndex(3);
                    ImGui::TextUnformatted(ev.responsable.c_str());
                }

                ImGui::EndTable();
            }

            ImGui::Spacing();
            comenzarCajaSuave("##BoxNuevaEtapa");
            if (g_fuentes.pequenaBold != nullptr)
            {
                ImGui::PushFont(g_fuentes.pequenaBold);
            }
            ImGui::TextColored(Paleta::TEXTO, "Registrar Nueva Etapa en el Lote");
            if (g_fuentes.pequenaBold != nullptr)
            {
                ImGui::PopFont();
            }
            campoTextoAntes("Etapa", "##EtapaLote", etapaInput, sizeof(etapaInput), 9.0f * em);
            ImGui::SameLine();
            campoTextoAntes("Responsable", "##RespLote", respInput, sizeof(respInput), 10.5f * em);
            const bool registrarEtapaEnter = campoTextoAntes(
                "Detalle", "##DetalleLote", descInput, sizeof(descInput),
                std::max(10.0f * em, ImGui::GetContentRegionAvail().x * 0.56f),
                ImGuiInputTextFlags_EnterReturnsTrue
            );
            ImGui::SameLine();
            if (botonPrimario("+ Registrar Etapa") || registrarEtapaEnter)
            {
                const std::string sEtapa = recortarEspacios(std::string(etapaInput));
                const std::string sDesc  = recortarEspacios(std::string(descInput));
                const std::string sResp  = recortarEspacios(std::string(respInput));
                if (!sEtapa.empty() && !sDesc.empty() && !sResp.empty())
                {
                    loteAct.registrarEvento(sEtapa, sDesc, sResp, obtenerFechaActual());
                    sistema.guardarDatosJSON(RUTA_PERSISTENCIA_JSON);
                    etapaInput[0] = '\0';
                    descInput[0] = '\0';
                    respInput[0] = '\0';
                    msgLote = "Etapa '" + sEtapa + "' registrada en el lote.";
                    exitoLote = true;
                }
                else
                {
                    msgLote = "Complete Etapa, Responsable y Detalle antes de registrar.";
                    exitoLote = false;
                }
            }
            if (!msgLote.empty())
            {
                ImGui::Spacing();
                dibujarBannerEstado(msgLote.c_str(), exitoLote);
            }
            terminarCajaSuave();
        }
        terminarTarjeta();

        ImGui::SameLine();

        // ---------------------------------------------------------------------
        // TARJETA DERECHA: INSUMOS PROXIMOS A VENCER (FEFO)
        // ---------------------------------------------------------------------
        comenzarTarjeta("CardPerecederos", ImVec2(0.0f, 0.0f), false, ImGuiWindowFlags_HorizontalScrollbar);
        if (g_fuentes.subtitulo != nullptr)
        {
            ImGui::PushFont(g_fuentes.subtitulo);
        }
        ImGui::TextColored(Paleta::TEXTO, "Insumos Proximos a Vencer");
        if (g_fuentes.subtitulo != nullptr)
        {
            ImGui::PopFont();
        }
        ImGui::SameLine();
        iconoAyudaDual("##TipMinHeap",
                       "Prioridad por Fecha de Vencimiento",
                       "Muestra siempre arriba el insumo con fecha de vencimiento mas cercana para evitar desperdicios. "
                       "Use 'Despachar a Produccion' al retirarlo de almacenes o agregue nuevas entradas abajo.",
                       "Cola de Prioridad Min-Heap FEFO (Designar::DynHeap)",
                       "Ordena automaticamente los insumos por fecha de vencimiento mas temprana. "
                       "top() consulta el proximo a caducar en O(1) y get() lo despacha en O(log n).");
        ImGui::SameLine();
        ImGui::TextColored(Paleta::TEXTO_SUAVE, "  Rotacion por fecha de expiracion");
        ImGui::Separator();
        ImGui::Spacing();

        if (sistema.tienePerecederos())
        {
            ProductoPanaderia prox = sistema.consultarProximoAVencer();
            fecha f = prox.getFechaVencimiento();

            comenzarCajaSuave("##BoxUrgenteFEFO", ImVec2(0.0f, 0.0f), Paleta::ALERTA_SUAVE);
            dibujarPill("PROXIMO A VENCER (USO INMEDIATO)", Paleta::ERROR_FONDO, Paleta::ERROR_TEXTO, g_fuentes.pequenaBold, true);
            ImGui::Spacing();
            if (g_fuentes.subtitulo != nullptr)
            {
                ImGui::PushFont(g_fuentes.subtitulo);
            }
            ImGui::TextColored(Paleta::TEXTO, "%s (%s)", prox.getNombre().c_str(), prox.getSKU().c_str());
            if (g_fuentes.subtitulo != nullptr)
            {
                ImGui::PopFont();
            }
            ImGui::TextColored(Paleta::ERROR_TEXTO, "Vencimiento: %02d/%02d/%04d", f.dia, f.mes, f.anio);
            ImGui::SameLine();
            ImGui::TextColored(Paleta::TEXTO_SUAVE, "   |   Stock disponible: %d   ", prox.getStockActual());
            ImGui::SameLine();
            if (botonPrimario("Despachar a Produccion"))
            {
                ProductoPanaderia desp = sistema.despacharProximoAVencer();
                historialDespachosFefo.append(desp);
                sistema.guardarDatosJSON(RUTA_PERSISTENCIA_JSON);
            }
            terminarCajaSuave();
        }
        else
        {
            dibujarBannerEstado("El almacen de perecederos no tiene insumos pendientes.", true);
        }

        ImGui::Spacing();
        comenzarCajaSuave("##BoxAddPerecedero");
        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PushFont(g_fuentes.pequenaBold);
        }
        ImGui::TextColored(Paleta::TEXTO, "Ingresar Nuevo Insumo Perecedero");
        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PopFont();
        }
        campoTextoAntes("Codigo", "##Per", skuPer, sizeof(skuPer), 7.6f * em);
        ImGui::SameLine();
        campoTextoAntes("Nombre", "##NomPer", nomPer, sizeof(nomPer), 10.5f * em);

        campoEnteroAntes("Cant.", "##CantPer", &stockPer, 9.2f * em);
        stockPer = std::clamp(stockPer, 0, 1000000);
        ImGui::SameLine();
        campoDecimalAntes("Costo($)", "##CostoPer", &costoPer, 9.6f * em, 0.5f, 1.0f, "%.2f");
        if (!std::isfinite(costoPer)) costoPer = 0.0f;
        costoPer = std::clamp(costoPer, 0.0f, 100000.0f);
        etiquetarCampo("Venc.");
        ImGui::SetNextItemWidth(3.2f * em);
        ImGui::InputInt("##dPer", &diaPer, 0, 0);
        ImGui::SameLine();
        ImGui::TextUnformatted("/");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(3.2f * em);
        ImGui::InputInt("##mPer", &mesPer, 0, 0);
        ImGui::SameLine();
        ImGui::TextUnformatted("/");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(4.5f * em);
        ImGui::InputInt("##aPer", &anioPer, 0, 0);

        if (botonPrimario("+ Ingresar Insumo a Control"))
        {
            std::string sSku = recortarEspacios(std::string(skuPer));
            std::string sNom = recortarEspacios(std::string(nomPer));
            if (sSku.empty())
            {
                msgPer = "Ingrese un codigo valido para el insumo perecedero.";
                exitoPer = false;
            }
            else if (stockPer <= 0)
            {
                msgPer = "La cantidad del insumo debe ser mayor que cero.";
                exitoPer = false;
            }
            else if (!esFechaValida(diaPer, mesPer, anioPer))
            {
                msgPer = "Fecha de vencimiento invalida (verifique dia/mes/anio reales).";
                exitoPer = false;
            }
            else if (sSku.rfind("MP", 0) != 0)
            {
                msgPer = "Solo se permiten insumos perecederos (el codigo debe empezar con 'MP-').";
                exitoPer = false;
            }
            else
            {
                if (!sNom.empty())
                {
                    sistema.registrarNombreSKU(sSku, sNom);
                }
                std::string nomFinal = sNom.empty() ? sistema.obtenerNombreSKU(sSku) : sNom;
                ProductoPanaderia nuevoPer(sSku, nomFinal, TipoMasaBase::BLANDA_ENRIQUECIDA,
                                           0, 0, 0, 0, 0, 1.0, stockPer, 5,
                                           {diaPer, mesPer, anioPer}, static_cast<double>(costoPer));
                sistema.registrarPerecedero(nuevoPer);
                sistema.guardarDatosJSON(RUTA_PERSISTENCIA_JSON);
                skuPer[0] = '\0';
                nomPer[0] = '\0';
                msgPer = "Insumo '" + nomFinal + "' agregado al control FEFO.";
                exitoPer = true;
            }
        }
        if (!msgPer.empty())
        {
            ImGui::Spacing();
            dibujarBannerEstado(msgPer.c_str(), exitoPer);
        }
        terminarCajaSuave();

        ImGui::Spacing();
        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PushFont(g_fuentes.pequenaBold);
        }
        ImGui::TextColored(Paleta::TEXTO_SUAVE, "PRIORIDAD DE CONSUMO EN OBRADOR (%zu en espera)", sistema.totalPerecederos());
        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PopFont();
        }

        // Copia no destructiva para mostrar la cola de prioridad ordenada en UI
        GestionPerecederos copiaCola = sistema.getAlmacenPerecederos();
        if (ImGui::BeginTable("TablaColaPerecederos", 5,
                              ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_NoBordersInBodyUntilResize |
                              ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY |
                              ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_Resizable,
                              ImVec2(0.0f, 8.5f * em)))
        {
            ImGui::TableSetupColumn("PRIORIDAD", ImGuiTableColumnFlags_WidthFixed, 6.6f * em);
            ImGui::TableSetupColumn("VENCIMIENTO", ImGuiTableColumnFlags_WidthFixed, 6.4f * em);
            ImGui::TableSetupColumn("INSUMO Y CODIGO", ImGuiTableColumnFlags_WidthFixed, 13.5f * em);
            ImGui::TableSetupColumn("CANT.", ImGuiTableColumnFlags_WidthFixed, 4.4f * em);
            ImGui::TableSetupColumn("ESTADO", ImGuiTableColumnFlags_WidthFixed, 5.4f * em);
            ImGui::TableHeadersRow();

            int rank = 1;
            while (copiaCola.tienePerecederos())
            {
                ProductoPanaderia item = copiaCola.despacharProximoAVencer();
                fecha fv = item.getFechaVencimiento();
                ImGui::TableNextRow();
                if (rank == 1)
                {
                    ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0,
                                           ImGui::ColorConvertFloat4ToU32(Paleta::ALERTA_SUAVE));
                }

                ImGui::TableSetColumnIndex(0);
                if (rank == 1)
                {
                    ImGui::TextColored(Paleta::ERROR_TEXTO, "#1 (Inmediato)");
                }
                else
                {
                    ImGui::Text("#%d", rank);
                }

                ImGui::TableSetColumnIndex(1);
                ImGui::TextColored(rank == 1 ? Paleta::ERROR_TEXTO : Paleta::TEXTO,
                                   "%02d/%02d/%04d", fv.dia, fv.mes, fv.anio);

                ImGui::TableSetColumnIndex(2);
                ImGui::Text("%s (%s)", item.getNombre().c_str(), item.getSKU().c_str());

                ImGui::TableSetColumnIndex(3);
                ImGui::Text("%d", item.getStockActual());

                ImGui::TableSetColumnIndex(4);
                if (rank == 1)
                {
                    dibujarPill("Urgente", Paleta::ERROR_FONDO, Paleta::ERROR_TEXTO, g_fuentes.pequenaBold);
                }
                else if (rank == 2)
                {
                    dibujarPill("Atencion", Paleta::ALERTA_FONDO, Paleta::ALERTA_TEXTO, g_fuentes.pequenaBold);
                }
                else
                {
                    dibujarPill("Normal", Paleta::EXITO_FONDO, Paleta::EXITO_TEXTO, g_fuentes.pequenaBold);
                }
                ++rank;
            }

            ImGui::EndTable();
        }

        if (!historialDespachosFefo.is_empty())
        {
            ImGui::Spacing();
            if (g_fuentes.pequenaBold != nullptr)
            {
                ImGui::PushFont(g_fuentes.pequenaBold);
            }
            ImGui::TextColored(Paleta::EXITO_TEXTO, "Despachados a produccion en esta sesion (%zu):", historialDespachosFefo.size());
            if (g_fuentes.pequenaBold != nullptr)
            {
                ImGui::PopFont();
            }

            if (ImGui::BeginTable("TablaDespachoFEFO", 3,
                                  ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg |
                                  ImGuiTableFlags_NoBordersInBodyUntilResize |
                                  ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY |
                                  ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_Resizable,
                                  ImVec2(0.0f, 5.2f * em)))
            {
                ImGui::TableSetupColumn("ORDEN", ImGuiTableColumnFlags_WidthFixed, 4.0f * em);
                ImGui::TableSetupColumn("VENCIMIENTO", ImGuiTableColumnFlags_WidthFixed, 6.6f * em);
                ImGui::TableSetupColumn("INSUMO", ImGuiTableColumnFlags_WidthFixed, 16.0f * em);
                ImGui::TableHeadersRow();

                for (Designar::nat_t i = 0; i < historialDespachosFefo.size(); ++i)
                {
                    const ProductoPanaderia& p = historialDespachosFefo[i];
                    fecha f = p.getFechaVencimiento();
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("%llu", static_cast<unsigned long long>(i + 1));
                    ImGui::TableSetColumnIndex(1);
                    ImGui::Text("%02d/%02d/%04d", f.dia, f.mes, f.anio);
                    ImGui::TableSetColumnIndex(2);
                    ImGui::Text("%s (%s)", p.getNombre().c_str(), p.getSKU().c_str());
                }

                ImGui::EndTable();
            }
        }
        terminarTarjeta();
    }

    // =========================================================================
    // PESTANA 5: KARDEX E INVENTARIO
    // =========================================================================

    void renderPestanaKardex(SistemaPanaderia& sistema)
    {
        static int dIni = 1, mIni = 11, aIni = 2026;
        static int dFin = 31, mFin = 12, aFin = 2026;
        static int filtroTipoIdx = 0;
        static char filtroTexto[64] = "";

        static char movSku[64] = "MP-HAR-001";
        static char movNombre[128] = "";
        static int movTipoIdx = 0;
        static float movCant = 25.0f;
        static char movDesc[160] = "Compra / reposicion de inventario";
        static std::string msgKardex;
        static bool exitoKardex = true;

        const bool avlOk = sistema.getKardex().verificarBalanceoAVL();
        const size_t totalReg = sistema.getKardex().totalMovimientos();

        dibujarEncabezadoSeccion(
            "Inventario y Movimientos",
            "Registro cronologico de entradas de compra, consumos de obrador, ajustes y ventas.",
            "##TipKardexHeader",
            "Como usar el Inventario y Movimientos",
            "Consulte todas las entradas, consumos de cocina y ventas en caja filtrando por rango de fechas, tipo "
            "o nombre del insumo. En la parte inferior puede anotar compras nuevas o ajustes de inventario.",
            "Arbol Binario Auto-Balanceado (Designar::AVLTree<MovimientoKardex>)",
            "Cada movimiento se inserta en O(log n) ordenado por fecha e idMovimiento secuencial. "
            "Las consultas por rango usan recorrido in-order acotado en O(log n + k)."
        );
        ImGui::SameLine();
        if (avlOk)
        {
            dibujarPill("Auditoria Balanceada (Correcto)", Paleta::EXITO_FONDO, Paleta::EXITO_TEXTO, g_fuentes.pequenaBold, true);
        }
        else
        {
            dibujarPill("Revision de Balanceo Requerida", Paleta::ERROR_FONDO, Paleta::ERROR_TEXTO, g_fuentes.pequenaBold, true);
        }
        ImGui::SameLine();
        iconoAyudaDual("##TipVerifyAVL",
                       "Estado del Registro Historico",
                       "Confirma que el historial cronologico de movimientos esta integro y ordenado correctamente "
                       "para consultas rapidas por fecha.",
                       "Verificacion de Invariante AVLTree::verify()",
                       "Comprueba en tiempo real que la diferencia de alturas en todo subarbol de Designar::AVLTree sea <= 1.");
        ImGui::SameLine();
        char lblTotalMov[48];
        std::snprintf(lblTotalMov, sizeof(lblTotalMov), "%zu Movimientos Activos", totalReg);
        dibujarPill(lblTotalMov, Paleta::SUPERFICIE_CODE, Paleta::TEXTO_CODIGO, g_fuentes.pequenaBold);
        ImGui::Spacing();

        const fecha fIni{dIni, mIni, aIni};
        const fecha fFin{dFin, mFin, aFin};
        const bool fechasFiltroValidas = esFechaValida(dIni, mIni, aIni) && esFechaValida(dFin, mFin, aFin);
        const bool rangoInvertido = fFin < fIni;
        Designar::DynArray<MovimientoKardex> movs =
            (fechasFiltroValidas && !rangoInvertido)
                ? sistema.getKardex().consultarPorRangoFechas(fIni, fFin)
                : Designar::DynArray<MovimientoKardex>();

        // Filtrado adicional en memoria para Tipo y busqueda de texto
        const std::string queryLower = aMinusculas(recortarEspacios(std::string(filtroTexto)));

        double sumEntradas = 0.0;
        double sumConsumos = 0.0;
        double sumVentas = 0.0;
        int cntEntradas = 0;
        int cntConsumos = 0;
        int cntVentas = 0;

        Designar::DynArray<MovimientoKardex> movsFiltrados(movs.size());
        for (Designar::nat_t i = 0; i < movs.size(); ++i)
        {
            const MovimientoKardex& m = movs[i];
            if (m.tipo == TipoMovimiento::ENTRADA_COMPRA)
            {
                sumEntradas += m.cantidad;
                ++cntEntradas;
            }
            else if (m.tipo == TipoMovimiento::EGRESO_PRODUCCION)
            {
                sumConsumos += m.cantidad;
                ++cntConsumos;
            }
            else if (m.tipo == TipoMovimiento::VENTA_POS)
            {
                sumVentas += m.cantidad;
                ++cntVentas;
            }

            if (filtroTipoIdx == 1 && m.tipo != TipoMovimiento::ENTRADA_COMPRA) continue;
            if (filtroTipoIdx == 2 && m.tipo != TipoMovimiento::EGRESO_PRODUCCION) continue;
            if (filtroTipoIdx == 3 && m.tipo != TipoMovimiento::AJUSTE_INVENTARIO) continue;
            if (filtroTipoIdx == 4 && m.tipo != TipoMovimiento::VENTA_POS) continue;

            if (!queryLower.empty())
            {
                const std::string haystack = aMinusculas(
                    m.codigoSKU + " " + sistema.obtenerNombreSKU(m.codigoSKU) + " " + m.descripcion
                );
                if (haystack.find(queryLower) == std::string::npos)
                {
                    continue;
                }
            }
            movsFiltrados.append(m);
        }

        const float anchoKpi = (ImGui::GetContentRegionAvail().x - 30.0f) * 0.25f;
        char v1[32], s1[48], v2[32], s2[48], v3[32], s3[48], v4[32], s4[48];
        std::snprintf(v1, sizeof(v1), "%llu", static_cast<unsigned long long>(movsFiltrados.size()));
        std::snprintf(s1, sizeof(s1), "de %llu en el rango", static_cast<unsigned long long>(movs.size()));
        std::snprintf(v2, sizeof(v2), "+%.2f", sumEntradas);
        std::snprintf(s2, sizeof(s2), "%d recepciones / compras", cntEntradas);
        std::snprintf(v3, sizeof(v3), "-%.2f", sumConsumos);
        std::snprintf(s3, sizeof(s3), "%d consumos de cocina", cntConsumos);
        std::snprintf(v4, sizeof(v4), "-%.0f und", sumVentas);
        std::snprintf(s4, sizeof(s4), "%d ventas en caja", cntVentas);

        dibujarTarjetaKPI("KpiKardex1", anchoKpi, "Movimientos Mostrados", v1, s1, Paleta::TEXTO,
                          "Consulta In-Order Acotada", "KardexInventario::consultarPorRangoFechas() en O(log n + k).",
                          "Resumen de Movimientos", "Indica cuantos registros coinciden con el rango de fechas y filtros seleccionados.");
        ImGui::SameLine();
        dibujarTarjetaKPI("KpiKardex2", anchoKpi, "Ingresos Registrados", v2, s2, Paleta::EXITO_TEXTO);
        ImGui::SameLine();
        dibujarTarjetaKPI("KpiKardex3", anchoKpi, "Consumos Produccion", v3, s3, Paleta::ALERTA_TEXTO);
        ImGui::SameLine();
        dibujarTarjetaKPI("KpiKardex4", anchoKpi, "Despachos Caja (POS)", v4, s4, Paleta::PRIMARIO);

        ImGui::Spacing();
        const float em = ImGui::GetFontSize();

        comenzarTarjeta("CardTablaKardex", ImVec2(0.0f, 0.0f), false);
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(Paleta::TEXTO_SUAVE, "Desde:"); ImGui::SameLine();
        ImGui::SetNextItemWidth(3.2f * em); ImGui::InputInt("##dIni", &dIni, 0, 0); ImGui::SameLine();
        ImGui::TextUnformatted("/"); ImGui::SameLine();
        ImGui::SetNextItemWidth(3.2f * em); ImGui::InputInt("##mIni", &mIni, 0, 0); ImGui::SameLine();
        ImGui::TextUnformatted("/"); ImGui::SameLine();
        ImGui::SetNextItemWidth(4.5f * em); ImGui::InputInt("##aIni", &aIni, 0, 0); ImGui::SameLine();
        ImGui::TextColored(Paleta::TEXTO_SUAVE, " Hasta:"); ImGui::SameLine();
        ImGui::SetNextItemWidth(3.2f * em); ImGui::InputInt("##dFin", &dFin, 0, 0); ImGui::SameLine();
        ImGui::TextUnformatted("/"); ImGui::SameLine();
        ImGui::SetNextItemWidth(3.2f * em); ImGui::InputInt("##mFin", &mFin, 0, 0); ImGui::SameLine();
        ImGui::TextUnformatted("/"); ImGui::SameLine();
        ImGui::SetNextItemWidth(4.5f * em); ImGui::InputInt("##aFin", &aFin, 0, 0); ImGui::SameLine();
        if (botonSecundario("Ver Todo"))
        {
            dIni = 1; mIni = 1; aIni = 2020;
            dFin = 31; mFin = 12; aFin = 2030;
            filtroTipoIdx = 0;
            filtroTexto[0] = '\0';
        }
        ImGui::SameLine();
        const char* tiposFiltro[] = {"Todos los Tipos", "Entrada (Compra)", "Salida (Produccion)", "Ajuste", "Venta (POS)"};
        ImGui::SetNextItemWidth(9.5f * em);
        ImGui::Combo("##FiltroTipo", &filtroTipoIdx, tiposFiltro, 5);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(10.0f * em);
        ImGui::InputTextWithHint("##FiltroTxt", "Buscar codigo o insumo...", filtroTexto, sizeof(filtroTexto));
        ImGui::SameLine();
        iconoAyudaDual("##TipFiltroKardex",
                       "Filtros de Busqueda",
                       "Escriba fechas Desde/Hasta validas, elija un tipo de movimiento o busque por nombre/codigo. "
                       "Presione 'Ver Todo' para restablecer el rango completo.",
                       "Recorrido Acotado por Rango O(log n + k)",
                       "El rango de fechas poda ramas fuera de [fechaInicio, fechaFin] directamente en el AVLTree.");

        if (!fechasFiltroValidas)
        {
            ImGui::Spacing();
            dibujarBannerEstado("Fecha invalida en el filtro de rango. Presione 'Ver Todo' o corrija dia/mes/anio.", false);
        }
        else if (rangoInvertido)
        {
            ImGui::Spacing();
            dibujarBannerEstado("Rango de fechas invalido: la fecha final es anterior a la fecha inicial.", false);
        }
        else if (movsFiltrados.is_empty())
        {
            ImGui::Spacing();
            ImGui::TextColored(Paleta::TEXTO_SUAVE, "No se encontraron movimientos que coincidan con los filtros actuales.");
        }

        ImGui::Spacing();
        const float altoTablaKardex = std::max(8.5f * em, ImGui::GetContentRegionAvail().y - 7.8f * em);
        if (ImGui::BeginTable("TablaKardexAVL", 7,
                              ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_NoBordersInBodyUntilResize |
                              ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY |
                              ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_Resizable |
                              ImGuiTableFlags_Sortable,
                              ImVec2(0.0f, altoTablaKardex)))
        {
            ImGui::TableSetupColumn("#", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoSort, 2.2f * em);
            ImGui::TableSetupColumn("FECHA",
                                    ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_PreferSortAscending,
                                    6.2f * em, 1);
            ImGui::TableSetupColumn("TIPO",
                                    ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortAscending,
                                    9.8f * em, 2);
            ImGui::TableSetupColumn("CODIGO",
                                    ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortAscending,
                                    7.6f * em, 3);
            ImGui::TableSetupColumn("NOMBRE DEL INSUMO / PRODUCTO",
                                    ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortAscending,
                                    13.5f * em, 4);
            ImGui::TableSetupColumn("CANTIDAD",
                                    ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortDescending,
                                    6.0f * em, 5);
            ImGui::TableSetupColumn("CONCEPTO / DETALLE",
                                    ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortAscending,
                                    22.0f * em, 6);
            ImGui::TableHeadersRow();

            std::vector<Designar::nat_t> ordenMovs(movsFiltrados.size());
            for (Designar::nat_t idx = 0; idx < movsFiltrados.size(); ++idx)
            {
                ordenMovs[idx] = idx;
            }
            ImGuiTableSortSpecs* sortSpecs = ImGui::TableGetSortSpecs();
            if (sortSpecs != nullptr)
            {
                if (sortSpecs->SpecsDirty)
                {
                    sortSpecs->SpecsDirty = false;
                }
                if (sortSpecs->SpecsCount > 0)
                {
                    const ImGuiTableColumnSortSpecs& spec = sortSpecs->Specs[0];
                    const bool desc = (spec.SortDirection == ImGuiSortDirection_Descending);
                    const int colId = static_cast<int>(spec.ColumnUserID);
                    std::stable_sort(ordenMovs.begin(), ordenMovs.end(),
                                     [&](Designar::nat_t ia, Designar::nat_t ib) {
                        const MovimientoKardex& ma = movsFiltrados[ia];
                        const MovimientoKardex& mb = movsFiltrados[ib];
                        switch (colId)
                        {
                            case 1:
                                return desc ? (mb < ma) : (ma < mb);
                            case 2:
                                return desc ? (static_cast<int>(ma.tipo) > static_cast<int>(mb.tipo))
                                            : (static_cast<int>(ma.tipo) < static_cast<int>(mb.tipo));
                            case 3:
                            {
                                const std::string sa = aMinusculas(ma.codigoSKU);
                                const std::string sb = aMinusculas(mb.codigoSKU);
                                return desc ? (sa > sb) : (sa < sb);
                            }
                            case 4:
                            {
                                const std::string na = aMinusculas(sistema.obtenerNombreSKU(ma.codigoSKU));
                                const std::string nb = aMinusculas(sistema.obtenerNombreSKU(mb.codigoSKU));
                                return desc ? (na > nb) : (na < nb);
                            }
                            case 5:
                                return desc ? (ma.cantidad > mb.cantidad) : (ma.cantidad < mb.cantidad);
                            case 6:
                            {
                                const std::string da = aMinusculas(ma.descripcion);
                                const std::string db = aMinusculas(mb.descripcion);
                                return desc ? (da > db) : (da < db);
                            }
                            default:
                                return false;
                        }
                    });
                }
            }

            for (size_t row = 0; row < ordenMovs.size(); ++row)
            {
                const MovimientoKardex& m = movsFiltrados[ordenMovs[row]];
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::Text("%zu", row + 1);

                ImGui::TableSetColumnIndex(1);
                ImGui::Text("%02d/%02d/%04d", m.fechaTransaccion.dia, m.fechaTransaccion.mes, m.fechaTransaccion.anio);

                ImGui::TableSetColumnIndex(2);
                if (m.tipo == TipoMovimiento::ENTRADA_COMPRA)
                {
                    dibujarPill("ENTRADA (Compra)", Paleta::EXITO_FONDO, Paleta::EXITO_TEXTO, g_fuentes.pequenaBold);
                }
                else if (m.tipo == TipoMovimiento::EGRESO_PRODUCCION)
                {
                    dibujarPill("SALIDA (Produccion)", Paleta::ALERTA_SUAVE, Paleta::ALERTA_TEXTO, g_fuentes.pequenaBold);
                }
                else if (m.tipo == TipoMovimiento::VENTA_POS)
                {
                    dibujarPill("VENTA (POS)", Paleta::PRIMARIO_SUAVE, Paleta::PRIMARIO, g_fuentes.pequenaBold);
                }
                else
                {
                    dibujarPill("AJUSTE", Paleta::SUPERFICIE_CODE, Paleta::TEXTO_CODIGO, g_fuentes.pequenaBold);
                }

                ImGui::TableSetColumnIndex(3);
                if (g_fuentes.mono != nullptr)
                {
                    ImGui::PushFont(g_fuentes.mono);
                }
                ImGui::TextColored(Paleta::TEXTO_CODIGO, "%s", m.codigoSKU.c_str());
                if (g_fuentes.mono != nullptr)
                {
                    ImGui::PopFont();
                }

                ImGui::TableSetColumnIndex(4);
                ImGui::TextUnformatted(sistema.obtenerNombreSKU(m.codigoSKU).c_str());

                ImGui::TableSetColumnIndex(5);
                if (m.tipo == TipoMovimiento::ENTRADA_COMPRA)
                {
                    ImGui::TextColored(Paleta::EXITO_TEXTO, "+%.2f", m.cantidad);
                }
                else if (m.tipo == TipoMovimiento::EGRESO_PRODUCCION || m.tipo == TipoMovimiento::VENTA_POS)
                {
                    ImGui::TextColored(Paleta::ERROR_TEXTO, "-%.2f", m.cantidad);
                }
                else
                {
                    ImGui::Text("%.2f", m.cantidad);
                }

                ImGui::TableSetColumnIndex(6);
                ImGui::TextUnformatted(m.descripcion.c_str());
            }

            ImGui::EndTable();
        }

        ImGui::Spacing();
        comenzarCajaSuave("##BoxRegKardex");
        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PushFont(g_fuentes.pequenaBold);
        }
        ImGui::TextColored(Paleta::TEXTO, "Registrar Movimiento Manual de Inventario");
        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PopFont();
        }
        ImGui::SameLine();
        iconoAyudaDual("##TipManualKardex",
                       "Anotar Compra o Ajuste",
                       "Ingrese el codigo del insumo o producto, la cantidad recibida y una breve descripcion. "
                       "Si es una compra de un producto existente, tambien aumenta su stock para ventas.",
                       "Insercion AVLTree O(log n) + Sincronizacion HashMap O(1)",
                       "Inserta el movimiento en el Arbol AVL, actualiza el diccionario SKU->Nombre y, si es compra de un producto, "
                       "suma existencias en HashMap antes de guardar JSON.");

        campoTextoAntes("Codigo", "##Mov", movSku, sizeof(movSku), 7.4f * em);
        ImGui::SameLine();
        campoTextoAntes("Nombre (si es nuevo)", "##NomMov", movNombre, sizeof(movNombre), 9.5f * em);
        ImGui::SameLine();
        const char* tiposMov[] = {"Entrada (Compra)", "Ajuste (Inventario)"};
        campoComboAntes("Tipo", "##TipoMov", &movTipoIdx, tiposMov, 2, 9.5f * em);
        campoDecimalAntes("Cant.", "##CantMov", &movCant, 9.6f * em, 1.0f, 5.0f, "%.2f");
        ImGui::SameLine();
        const bool registrarMovEnter = campoTextoAntes(
            "Concepto", "##DescMov", movDesc, sizeof(movDesc), 14.0f * em, ImGuiInputTextFlags_EnterReturnsTrue
        );
        ImGui::SameLine();
        if (botonPrimario("+ Registrar Movimiento") || registrarMovEnter)
        {
            std::string sSku  = recortarEspacios(std::string(movSku));
            std::string sNom  = recortarEspacios(std::string(movNombre));
            std::string sDesc = recortarEspacios(std::string(movDesc));

            if (sSku.empty())
            {
                msgKardex = "Ingrese un codigo valido para registrar el movimiento.";
                exitoKardex = false;
            }
            else if (!std::isfinite(movCant) || movCant <= 0.0f)
            {
                msgKardex = "La cantidad del movimiento debe ser mayor que cero.";
                exitoKardex = false;
            }
            else
            {
                if (!sNom.empty())
                {
                    sistema.registrarNombreSKU(sSku, sNom);
                }
                TipoMovimiento tipo = (movTipoIdx == 1)
                                          ? TipoMovimiento::AJUSTE_INVENTARIO
                                          : TipoMovimiento::ENTRADA_COMPRA;
                sistema.registrarMovimientoInventario({
                    obtenerFechaActual(), sSku, tipo, static_cast<double>(movCant),
                    sDesc.empty() ? "Movimiento manual de inventario" : sDesc
                });
                ProductoPanaderia* prod = sistema.buscarProducto(sSku);
                if (prod != nullptr && tipo == TipoMovimiento::ENTRADA_COMPRA)
                {
                    prod->aumentarStock(static_cast<int>(std::llround(movCant)));
                }
                sistema.guardarDatosJSON(RUTA_PERSISTENCIA_JSON);
                msgKardex = "Movimiento registrado para " + sSku + " (" + sistema.obtenerNombreSKU(sSku) + ").";
                exitoKardex = true;
                movNombre[0] = '\0';
            }
        }
        if (!msgKardex.empty())
        {
            dibujarBannerEstado(msgKardex.c_str(), exitoKardex);
        }
        terminarCajaSuave();
        terminarTarjeta();
    }

    // =========================================================================
    // PESTANA 6: PLANIFICACION DE PRODUCCION Y RENDIMIENTO (STITCH + BENCHMARK)
    // =========================================================================

    Designar::DynArray<Bakery::TareaProduccion> cargarJornadaInicial(const SistemaPanaderia& sistema)
    {
        struct PlantillaOrden
        {
            const char* id;
            const char* skuFallback;
            int horaEntrega;
            int procesoFallback;
            const char* horno;
            int prioridad;
        };

        const PlantillaOrden plantillas[] = {
            {"ORD-0001", "PAN-JAM-001", 510, 215, "Horno Rotativo", 2},
            {"ORD-0002", "PAN-CAN-001", 390, 112, "Horno de Solera", 1},
            {"ORD-0003", "PAN-CAM-001", 690, 280, "Horno de Solera", 2},
            {"ORD-0004", "PAN-JAM-001", 435, 215, "Horno Rotativo", 1},
            {"ORD-0005", "PAN-CAN-001", 840, 112, "Horno de Conveccion", 3},
            {"ORD-0006", "PAN-CAM-001", 465, 280, "Horno de Solera", 1},
            {"ORD-0007", "PAN-JAM-001", 600, 215, "Horno Rotativo", 3},
            {"ORD-0008", "PAN-CAN-001", 375, 112, "Horno de Solera", 1},
            {"ORD-0009", "PAN-CAM-001", 750, 280, "Horno de Solera", 2},
            {"ORD-0010", "PAN-JAM-001", 540, 215, "Horno Rotativo", 2},
            {"ORD-0011", "PAN-CAN-001", 900, 112, "Horno de Conveccion", 3},
            {"ORD-0012", "PAN-CAM-001", 450, 280, "Horno de Solera", 2}
        };

        const Designar::DynArray<ProductoPanaderia*>& productos = sistema.obtenerListaProductos();
        const size_t totalPlantillas = sizeof(plantillas) / sizeof(plantillas[0]);
        Designar::DynArray<Bakery::TareaProduccion> jornada(totalPlantillas);

        for (size_t i = 0; i < totalPlantillas; ++i)
        {
            const PlantillaOrden& pl = plantillas[i];
            std::string sku = pl.skuFallback;
            int tiempoProc = pl.procesoFallback;

            if (!productos.is_empty())
            {
                const ProductoPanaderia* prod = productos[i % productos.size()];
                if (prod != nullptr)
                {
                    sku = prod->getSKU();
                    int sumaTiempos = prod->getTiempoFermentacion() + prod->getTiempoHorneado();
                    if (sumaTiempos > 0)
                    {
                        tiempoProc = sumaTiempos;
                    }
                }
            }

            jornada.append(Bakery::TareaProduccion(
                pl.id, sku, pl.horaEntrega, tiempoProc, pl.horno, pl.prioridad
            ));
        }

        return jornada;
    }

    double obtenerMejorPromedioGrupo(const Designar::DynArray<Bakery::ResultadoBenchmark>& resultados,
                                     int tamano,
                                     Bakery::EstadoLista estado)
    {
        double mejor = -1.0;
        for (Designar::nat_t i = 0; i < resultados.size(); ++i)
        {
            const Bakery::ResultadoBenchmark& r = resultados[i];
            if (r.tamano == tamano && r.estado == estado)
            {
                if (mejor < 0.0 || r.tiempoPromedioUs < mejor)
                {
                    mejor = r.tiempoPromedioUs;
                }
            }
        }
        return mejor;
    }

    /**
     * Dibuja grafico de barras verticales agrupadas con ImDrawList para los 4 escenarios y 3 metodos.
     */
    void dibujarGraficoBarrasBenchmark(const Designar::DynArray<Bakery::ResultadoBenchmark>& resultados,
                                       int tamanoObjetivo)
    {
        struct GrupoEscenario
        {
            Bakery::EstadoLista estado;
            double min[3]  = {0.0, 0.0, 0.0};
            double prom[3] = {0.0, 0.0, 0.0};
            double max[3]  = {0.0, 0.0, 0.0};
            bool ok[3]     = {false, false, false};
        };

        GrupoEscenario grupos[4];
        grupos[0].estado = Bakery::EstadoLista::ALEATORIO;
        grupos[1].estado = Bakery::EstadoLista::CASI_ORDENADO;
        grupos[2].estado = Bakery::EstadoLista::ORDENADO;
        grupos[3].estado = Bakery::EstadoLista::INVERSO;

        double maxValor = 0.0;
        for (Designar::nat_t i = 0; i < resultados.size(); ++i)
        {
            const Bakery::ResultadoBenchmark& r = resultados[i];
            if (r.tamano != tamanoObjetivo)
            {
                continue;
            }
            int gIdx = -1;
            for (int g = 0; g < 4; ++g)
            {
                if (grupos[g].estado == r.estado)
                {
                    gIdx = g;
                    break;
                }
            }
            if (gIdx < 0)
            {
                continue;
            }
            int aIdx = 0;
            if (r.algoritmo == Bakery::AlgoritmoOrdenamiento::MERGE_SORT) aIdx = 1;
            else if (r.algoritmo == Bakery::AlgoritmoOrdenamiento::QUICK_SORT) aIdx = 2;

            grupos[gIdx].min[aIdx]  = r.tiempoMinimoUs;
            grupos[gIdx].prom[aIdx] = r.tiempoPromedioUs;
            grupos[gIdx].max[aIdx]  = r.tiempoMaximoUs;
            grupos[gIdx].ok[aIdx]   = true;
            if (r.tiempoPromedioUs > maxValor)
            {
                maxValor = r.tiempoPromedioUs;
            }
        }

        if (maxValor <= 0.0)
        {
            maxValor = 1.0;
        }

        const float em = ImGui::GetFontSize();
        comenzarCajaSuave("##BoxGraficoBarras");
        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PushFont(g_fuentes.pequenaBold);
        }
        ImGui::TextColored(Paleta::TEXTO, "Tiempos de Procesamiento (ms)  |  Muestra n = %d", tamanoObjetivo);
        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PopFont();
        }
        ImGui::SameLine();
        iconoInfoTecnica("##TipGraficoBarras",
                         "Comparativa Empirica de Algoritmos DeSiGNAR",
                         "Adaptativo = Designar::insertion_sort\n"
                         "Equilibrado = Designar::merge_sort\n"
                         "Particionado = Designar::quicksort\n"
                         "Pase el cursor sobre cada barra para ver Min / Prom / Max exactos.");

        const ImVec4 coloresBarra[3] = {
            Paleta::PRIMARIO,
            Paleta::SECUNDARIO_BARRA,
            Paleta::EXITO_TEXTO
        };
        const Bakery::AlgoritmoOrdenamiento algosRef[3] = {
            Bakery::AlgoritmoOrdenamiento::INSERTION_SORT,
            Bakery::AlgoritmoOrdenamiento::MERGE_SORT,
            Bakery::AlgoritmoOrdenamiento::QUICK_SORT
        };
        const char* labelsCortos[3] = {"Adaptativo", "Equilibrado", "Particionado"};

        // Leyenda compacta
        for (int a = 0; a < 3; ++a)
        {
            if (a > 0)
            {
                ImGui::SameLine();
            }
            const ImVec2 pDot = ImGui::GetCursorScreenPos();
            ImGui::Dummy(ImVec2(10.0f, em));
            ImGui::GetWindowDrawList()->AddCircleFilled(
                ImVec2(pDot.x + 5.0f, pDot.y + em * 0.55f),
                4.5f, ImGui::ColorConvertFloat4ToU32(coloresBarra[a]), 12
            );
            ImGui::SameLine();
            if (g_fuentes.pequena != nullptr)
            {
                ImGui::PushFont(g_fuentes.pequena);
            }
            ImGui::TextColored(Paleta::TEXTO_SUAVE, "%s", labelsCortos[a]);
            if (g_fuentes.pequena != nullptr)
            {
                ImGui::PopFont();
            }
        }

        const float anchoCanvas = std::max(260.0f, ImGui::GetContentRegionAvail().x);
        const float altoCanvas  = 9.8f * em;
        const ImVec2 origen = ImGui::GetCursorScreenPos();
        ImGui::InvisibleButton("##LienzoGraficoBench", ImVec2(anchoCanvas, altoCanvas));

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float padLeft   = 3.8f * em;
        const float padRight  = 10.0f;
        const float padTop    = 1.4f * em;
        const float padBottom = 1.6f * em;

        const float x0 = origen.x + padLeft;
        const float x1 = origen.x + anchoCanvas - padRight;
        const float y0 = origen.y + padTop;
        const float y1 = origen.y + altoCanvas - padBottom;
        const float chartW = std::max(40.0f, x1 - x0);
        const float chartH = std::max(40.0f, y1 - y0);

        ImFont* fPeq = (g_fuentes.pequena != nullptr) ? g_fuentes.pequena : ImGui::GetFont();
        const float fSz = fPeq->FontSize * 0.90f;

        // Lineas guia horizontales (0%, 50%, 100%)
        for (int s = 0; s <= 2; ++s)
        {
            const float frac = static_cast<float>(s) * 0.5f;
            const float yLine = y1 - frac * chartH;
            dl->AddLine(ImVec2(x0, yLine), ImVec2(x1, yLine),
                        ImGui::ColorConvertFloat4ToU32(Paleta::BORDE), 1.0f);
            char lblY[24];
            std::snprintf(lblY, sizeof(lblY), "%.3f", maxValor * US_A_MS * static_cast<double>(frac));
            const ImVec2 tSz = fPeq->CalcTextSizeA(fSz, FLT_MAX, 0.0f, lblY);
            dl->AddText(fPeq, fSz, ImVec2(x0 - tSz.x - 6.0f, yLine - tSz.y * 0.5f),
                        ImGui::ColorConvertFloat4ToU32(Paleta::TEXTO_SUAVE), lblY);
        }

        const ImVec2 mousePos = ImGui::GetMousePos();
        const bool mouseEnCanvas = ImGui::IsItemHovered();
        const float groupW = chartW / 4.0f;
        const float barW = std::clamp(groupW * 0.20f, 10.0f, 26.0f);
        const float gapBar = std::max(3.0f, barW * 0.25f);
        const float totalBarsW = barW * 3.0f + gapBar * 2.0f;

        for (int g = 0; g < 4; ++g)
        {
            const float gxCenter = x0 + groupW * (static_cast<float>(g) + 0.5f);
            const char* lblEsc = nombreAmigableEscenario(grupos[g].estado);
            const ImVec2 escSz = fPeq->CalcTextSizeA(fSz, FLT_MAX, 0.0f, lblEsc);
            dl->AddText(fPeq, fSz, ImVec2(gxCenter - escSz.x * 0.5f, y1 + 4.0f),
                        ImGui::ColorConvertFloat4ToU32(Paleta::TEXTO_SUAVE), lblEsc);

            const float startX = gxCenter - totalBarsW * 0.5f;
            for (int a = 0; a < 3; ++a)
            {
                if (!grupos[g].ok[a])
                {
                    continue;
                }
                const float bx0 = startX + static_cast<float>(a) * (barW + gapBar);
                const float bx1 = bx0 + barW;
                const float ratio = static_cast<float>(grupos[g].prom[a] / maxValor);
                const float barH = std::max(3.0f, ratio * chartH);
                const float by0 = y1 - barH;

                dl->AddRectFilled(ImVec2(bx0, by0), ImVec2(bx1, y1),
                                  ImGui::ColorConvertFloat4ToU32(coloresBarra[a]), 4.0f, ImDrawFlags_RoundCornersTop);

                char valTxt[24];
                std::snprintf(valTxt, sizeof(valTxt), "%.3f", grupos[g].prom[a] * US_A_MS);
                const ImVec2 vSz = fPeq->CalcTextSizeA(fSz * 0.92f, FLT_MAX, 0.0f, valTxt);
                dl->AddText(fPeq, fSz * 0.92f,
                            ImVec2(bx0 + (barW - vSz.x) * 0.5f, by0 - vSz.y - 2.0f),
                            ImGui::ColorConvertFloat4ToU32(Paleta::TEXTO), valTxt);

                if (mouseEnCanvas &&
                    mousePos.x >= bx0 && mousePos.x <= bx1 &&
                    mousePos.y >= by0 - 8.0f && mousePos.y <= y1)
                {
                    char tipTit[96];
                    char tipDet[256];
                    std::snprintf(tipTit, sizeof(tipTit), "%s (%s)",
                                  Bakery::nombreAlgoritmo(algosRef[a]).c_str(),
                                  Bakery::nombreEstadoLista(grupos[g].estado).c_str());
                    std::snprintf(tipDet, sizeof(tipDet),
                                  "Prom: %.4f ms | Min: %.4f ms | Max: %.4f ms\n%s",
                                  grupos[g].prom[a] * US_A_MS,
                                  grupos[g].min[a] * US_A_MS,
                                  grupos[g].max[a] * US_A_MS,
                                  detalleTecnicoMetodo(algosRef[a]));
                    mostrarTooltipTecnico(tipTit, tipDet);
                }
            }
        }
        terminarCajaSuave();
    }

    void renderPestanaPlanificacion(SistemaPanaderia& sistema)
    {
        static Designar::DynArray<Bakery::TareaProduccion> jornada;
        static bool jornadaInicializada = false;
        static int idxCriterioPlan = 0;
        static int idxAlgoPlan = 0;
        static int ultimoIdxCriterioPlan = -1;
        static int ultimoIdxAlgoPlan = -1;
        static bool ordenDescendente = false;
        static double ultimoTiempoPlanUs = 0.0;
        static bool mostrarNuevaOrden = false;
        static Designar::rng_t rngDesorden(20261127ULL);

        static char nuevaOrdenId[32] = "ORD-0013";
        static int idxSkuNueva = 0;
        static char nuevaSkuManual[64] = "PAN-JAM-001";
        static int ultimoIdxSkuCombo = -1;
        static int nuevaHora = 9;
        static int nuevoMinuto = 30;
        static int nuevoTiempoProc = 140;
        static int idxHornoNuevo = 0;
        static int idxPrioNueva = 0;
        static std::string msgNuevaTarea;
        static bool exitoNuevaTarea = true;

        const char* labelsCriterios[] = {
            "Hora de Entrega (Ascendente)",
            "Tiempo de Proceso (Descendente)",
            "Prioridad (1 Alta a 3 Baja)"
        };
        const char* labelsMetodos[] = {
            "Rapido Adaptativo (Recomendado)",
            "Equilibrado Estable",
            "Particionado Rapido"
        };
        const Bakery::CriterioOrdenamiento criteriosEnum[] = {
            Bakery::CriterioOrdenamiento::HORA_ENTREGA,
            Bakery::CriterioOrdenamiento::TIEMPO_PROCESO,
            Bakery::CriterioOrdenamiento::PRIORIDAD
        };
        const Bakery::AlgoritmoOrdenamiento algoritmosEnum[] = {
            Bakery::AlgoritmoOrdenamiento::INSERTION_SORT,
            Bakery::AlgoritmoOrdenamiento::MERGE_SORT,
            Bakery::AlgoritmoOrdenamiento::QUICK_SORT
        };

        auto direccionNaturalCriterio = [](int idxCrit) -> bool {
            return idxCrit == 1; // TIEMPO_PROCESO es descendente por defecto
        };

        auto aplicarOrdenJornada = [&](Bakery::CriterioOrdenamiento crit, Bakery::AlgoritmoOrdenamiento algo) -> double {
            if (g_modoTecnico)
            {
                return Bakery::medirTiempoEjecucion(jornada, algo, crit);
            }
            Bakery::ordenarPlanificacion(jornada, crit);
            return 0.0;
        };

        auto ordenarConDireccion = [&](int idxCrit, int idxAlgo, bool descendente) -> double {
            const double tUs = aplicarOrdenJornada(criteriosEnum[idxCrit], algoritmosEnum[idxAlgo]);
            if (descendente != direccionNaturalCriterio(idxCrit) && jornada.size() > 1)
            {
                Designar::nat_t l = 0;
                Designar::nat_t r = jornada.size() - 1;
                while (l < r)
                {
                    std::swap(jornada[l], jornada[r]);
                    ++l;
                    --r;
                }
            }
            return tUs;
        };

        if (!jornadaInicializada)
        {
            jornada = cargarJornadaInicial(sistema);
            jornadaInicializada = true;
            ordenDescendente = direccionNaturalCriterio(idxCriterioPlan);
        }

        if (ultimoIdxCriterioPlan != idxCriterioPlan)
        {
            ordenDescendente = direccionNaturalCriterio(idxCriterioPlan);
            ultimoTiempoPlanUs = ordenarConDireccion(idxCriterioPlan, idxAlgoPlan, ordenDescendente);
            ultimoIdxCriterioPlan = idxCriterioPlan;
            ultimoIdxAlgoPlan = idxAlgoPlan;
        }
        else if (g_modoTecnico && ultimoIdxAlgoPlan != idxAlgoPlan)
        {
            ultimoTiempoPlanUs = ordenarConDireccion(idxCriterioPlan, idxAlgoPlan, ordenDescendente);
            ultimoIdxAlgoPlan = idxAlgoPlan;
        }

        dibujarEncabezadoSeccion(
            "Planificacion de Produccion",
            "Organice la secuencia diaria de horneado segun hora de entrega, tiempo de proceso o prioridad.",
            "##TipPlanHeader",
            "Como usar la Planificacion Diaria",
            "Elija el criterio por el que desea organizar las horneadas del dia o agregue nuevas ordenes con '+ Nueva Orden'. "
            "Use 'Restablecer' para volver a la jornada base del dia.",
            "Designar::DynArray + Algoritmos de Ordenamiento + clock_t",
            "Las ordenes se almacenan en Designar::DynArray<TareaProduccion> y se ordenan mediante functores "
            "(CompararPorHoraEntrega, CompararPorTiempoProceso, CompararPorPrioridad). "
            "En modo usuario usa InsertionSort por defecto; en --tecnico permite comparar algoritmos."
        );
        ImGui::Spacing();

        const float em = ImGui::GetFontSize();

        // ---------------------------------------------------------------------
        // TARJETA UNICA ANCHO COMPLETO: PLANIFICACION DE PRODUCCION
        // ---------------------------------------------------------------------
        comenzarTarjeta("CardPlanificacion", ImVec2(0.0f, 0.0f), false, ImGuiWindowFlags_HorizontalScrollbar);
        if (g_fuentes.subtitulo != nullptr)
        {
            ImGui::PushFont(g_fuentes.subtitulo);
        }
        ImGui::TextColored(Paleta::TEXTO, "Secuencia Diaria de Horno");
        if (g_fuentes.subtitulo != nullptr)
        {
            ImGui::PopFont();
        }
        ImGui::SameLine();
        char lblOrd[40];
        std::snprintf(lblOrd, sizeof(lblOrd), "%zu ordenes", jornada.size());
        dibujarPill(lblOrd, Paleta::SUPERFICIE_CODE, Paleta::TEXTO_CODIGO, g_fuentes.pequenaBold);
        ImGui::SameLine();
        if (botonSecundario(mostrarNuevaOrden ? "Cerrar Formulario" : "+ Nueva Orden"))
        {
            mostrarNuevaOrden = !mostrarNuevaOrden;
        }
        ImGui::Separator();
        ImGui::Spacing();

        comenzarCajaSuave("##BoxControlesPlan");
        campoComboAntes("Criterio", "##CriterioPlan", &idxCriterioPlan, labelsCriterios, 3,
                        std::min(22.0f * em, ImGui::GetContentRegionAvail().x * 0.44f));
        ImGui::SameLine();
        iconoAyudaDual("##TipCritPlan",
                       "Criterios de Organizacion",
                       "Hora de Entrega: atiende primero los pedidos mas tempranos.\n"
                       "Tiempo de Proceso: inicia por los panes que requieren mas fermentacion/horno.\n"
                       "Prioridad: prioriza los pedidos urgentes (1 Alta antes que 3 Baja).",
                       "Functores de Comparacion Dinamica",
                       "CompararPorHoraEntrega (asc), CompararPorTiempoProceso (desc) y CompararPorPrioridad (asc) "
                       "en include/CriteriosOrdenamiento.hpp.");

        if (g_modoTecnico)
        {
            campoComboAntes("Metodo", "##AlgoPlan", &idxAlgoPlan, labelsMetodos, 3,
                            std::min(22.0f * em, ImGui::GetContentRegionAvail().x * 0.44f));
            ImGui::SameLine();
            iconoInfoTecnica("##TipAlgoPlan",
                             "Algoritmo de Ordenamiento Seleccionado",
                             detalleTecnicoMetodo(algoritmosEnum[idxAlgoPlan]));
        }

        ImGui::Spacing();
        if (botonPrimario("Aplicar Orden"))
        {
            ultimoTiempoPlanUs = ordenarConDireccion(idxCriterioPlan, idxAlgoPlan, ordenDescendente);
            ultimoIdxCriterioPlan = idxCriterioPlan;
            ultimoIdxAlgoPlan = idxAlgoPlan;
        }
        ImGui::SameLine();
        if (botonSecundario("Alterar Orden"))
        {
            if (jornada.size() > 1)
            {
                for (Designar::nat_t i = jornada.size() - 1; i > 0; --i)
                {
                    std::uniform_int_distribution<Designar::nat_t> distPos(0, i);
                    Designar::nat_t j = distPos(rngDesorden);
                    if (i != j)
                    {
                        std::swap(jornada[i], jornada[j]);
                    }
                }
            }
            ultimoTiempoPlanUs = -1.0;
        }
        ImGui::SameLine();
        if (botonSecundario("Restablecer"))
        {
            jornada = cargarJornadaInicial(sistema);
            ordenDescendente = direccionNaturalCriterio(idxCriterioPlan);
            ultimoTiempoPlanUs = ordenarConDireccion(idxCriterioPlan, idxAlgoPlan, ordenDescendente);
            ultimoIdxCriterioPlan = idxCriterioPlan;
            ultimoIdxAlgoPlan = idxAlgoPlan;
        }
        terminarCajaSuave();

        ImGui::Spacing();
        if (ultimoTiempoPlanUs >= 0.0)
        {
            const char* dirLabel = ordenDescendente ? "Descendente" : "Ascendente";
            char msgOrdenOk[192];
            if (g_modoTecnico)
            {
                std::snprintf(msgOrdenOk, sizeof(msgOrdenOk),
                              "Orden aplicado por %s (%s) en %.4f ms",
                              Bakery::nombreCriterio(criteriosEnum[idxCriterioPlan]).c_str(),
                              dirLabel,
                              ultimoTiempoPlanUs * US_A_MS);
                char tipOrdenTec[192];
                std::snprintf(tipOrdenTec, sizeof(tipOrdenTec),
                              "Ejecutado con %s sobre Designar::DynArray<TareaProduccion> (%zu elementos).",
                              Bakery::nombreAlgoritmo(algoritmosEnum[idxAlgoPlan]).c_str(),
                              jornada.size());
                dibujarBannerEstado(msgOrdenOk, true, "Medicion Real en Milisegundos", tipOrdenTec);
            }
            else
            {
                std::snprintf(msgOrdenOk, sizeof(msgOrdenOk),
                              "Planificacion ordenada por %s (%s).",
                              Bakery::nombreCriterio(criteriosEnum[idxCriterioPlan]).c_str(),
                              dirLabel);
                dibujarBannerEstado(msgOrdenOk, true);
            }
        }
        else
        {
            dibujarBannerEstado("Secuencia alterada manualmente. Presione 'Aplicar Orden' para reorganizar.", false);
        }

        if (mostrarNuevaOrden)
        {
            ImGui::Spacing();
            comenzarCajaSuave("##BoxNuevaOrden");
            const Designar::DynArray<ProductoPanaderia*>& productos = sistema.obtenerListaProductos();
            if (!productos.is_empty())
            {
                idxSkuNueva = std::clamp(idxSkuNueva, 0, static_cast<int>(productos.size()) - 1);
                if (ultimoIdxSkuCombo != idxSkuNueva)
                {
                    const ProductoPanaderia* pSel = productos[static_cast<Designar::nat_t>(idxSkuNueva)];
                    if (pSel != nullptr)
                    {
                        std::snprintf(nuevaSkuManual, sizeof(nuevaSkuManual), "%s", pSel->getSKU().c_str());
                        int suma = pSel->getTiempoFermentacion() + pSel->getTiempoHorneado();
                        if (suma > 0)
                        {
                            nuevoTiempoProc = suma;
                        }
                    }
                    ultimoIdxSkuCombo = idxSkuNueva;
                }

                const ProductoPanaderia* pActual = productos[static_cast<Designar::nat_t>(idxSkuNueva)];
                if (pActual != nullptr)
                {
                    char previewProd[160];
                    std::snprintf(previewProd, sizeof(previewProd), "%s - %s",
                                  pActual->getSKU().c_str(), pActual->getNombre().c_str());
                    if (comenzarComboAntes("Producto", "##NuevoPlan", previewProd,
                                           std::min(24.0f * em, ImGui::GetContentRegionAvail().x * 0.62f)))
                    {
                        for (Designar::nat_t i = 0; i < productos.size(); ++i)
                        {
                            const ProductoPanaderia* p = productos[i];
                            if (p == nullptr)
                            {
                                continue;
                            }
                            char itemLbl[160];
                            std::snprintf(itemLbl, sizeof(itemLbl), "%s - %s",
                                          p->getSKU().c_str(), p->getNombre().c_str());
                            if (ImGui::Selectable(itemLbl, static_cast<int>(i) == idxSkuNueva))
                            {
                                idxSkuNueva = static_cast<int>(i);
                            }
                        }
                        ImGui::EndCombo();
                    }
                }
            }

            campoTextoAntes("Orden", "##OrdenNewPlan", nuevaOrdenId, sizeof(nuevaOrdenId), 7.0f * em);
            ImGui::SameLine();
            const bool agregarTareaEnter = campoTextoAntes(
                "Codigo", "##NewPlan", nuevaSkuManual, sizeof(nuevaSkuManual), 8.5f * em, ImGuiInputTextFlags_EnterReturnsTrue
            );

            campoEnteroAntes("Hora", "##HoraNewPlan", &nuevaHora, 3.6f * em, 0, 0);
            nuevaHora = std::clamp(nuevaHora, 0, 23);
            ImGui::SameLine();
            campoEnteroAntes("Min", "##MinNewPlan", &nuevoMinuto, 3.6f * em, 0, 0);
            nuevoMinuto = std::clamp(nuevoMinuto, 0, 59);
            ImGui::SameLine();
            campoEnteroAntes("Dur.(m)", "##DurNewPlan", &nuevoTiempoProc, 5.2f * em, 5, 15);
            if (nuevoTiempoProc < 1)
            {
                nuevoTiempoProc = 1;
            }

            const char* hornosOpc[] = {"Horno Rotativo", "Horno de Solera", "Horno de Conveccion"};
            const char* priosOpc[] = {"1 - Alta", "2 - Media", "3 - Baja"};
            campoComboAntes("Horno", "##HornoNewPlan", &idxHornoNuevo, hornosOpc, 3, 9.8f * em);
            ImGui::SameLine();
            campoComboAntes("Prio.", "##PrioNewPlan", &idxPrioNueva, priosOpc, 3, 6.8f * em);

            if (botonPrimario("Agregar a Jornada") || agregarTareaEnter)
            {
                std::string sId  = recortarEspacios(std::string(nuevaOrdenId));
                std::string sSku = recortarEspacios(std::string(nuevaSkuManual));
                if (sId.empty() || sSku.empty())
                {
                    msgNuevaTarea = "Ingrese un identificador de orden y un codigo validos.";
                    exitoNuevaTarea = false;
                }
                else
                {
                    jornada.append(Bakery::TareaProduccion(
                        sId, sSku, nuevaHora * 60 + nuevoMinuto, nuevoTiempoProc,
                        hornosOpc[idxHornoNuevo], idxPrioNueva + 1
                    ));
                    ultimoTiempoPlanUs = ordenarConDireccion(
                        idxCriterioPlan, idxAlgoPlan, ordenDescendente
                    );
                    ultimoIdxCriterioPlan = idxCriterioPlan;
                    ultimoIdxAlgoPlan = idxAlgoPlan;

                    char nextId[32];
                    std::snprintf(nextId, sizeof(nextId), "ORD-%04llu",
                                  static_cast<unsigned long long>(jornada.size() + 1));
                    std::snprintf(nuevaOrdenId, sizeof(nuevaOrdenId), "%s", nextId);
                    msgNuevaTarea = "Orden agregada y jornada reordenada.";
                    exitoNuevaTarea = true;
                }
            }
            if (!msgNuevaTarea.empty())
            {
                ImGui::SameLine();
                ImGui::TextColored(exitoNuevaTarea ? Paleta::EXITO_TEXTO : Paleta::ERROR_TEXTO,
                                   "%s", msgNuevaTarea.c_str());
            }
            terminarCajaSuave();
        }

        ImGui::Spacing();
        if (g_fuentes.pequena != nullptr)
        {
            ImGui::PushFont(g_fuentes.pequena);
        }
        ImGui::TextColored(Paleta::TEXTO_SUAVE,
                           "Consejo: haga clic en las cabeceras ENTREGA, PROCESO o PRIORIDAD para reordenar (ascendente/descendente).");
        if (g_fuentes.pequena != nullptr)
        {
            ImGui::PopFont();
        }
        const float altoTablaPlan = std::max(8.5f * em, ImGui::GetContentRegionAvail().y - 0.3f * em);
        if (ImGui::BeginTable("TablaPlanificacionCocina", 7,
                              ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_NoBordersInBodyUntilResize |
                              ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY |
                              ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_Resizable |
                              ImGuiTableFlags_Sortable,
                              ImVec2(0.0f, altoTablaPlan)))
        {
            ImGui::TableSetupColumn("#", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoSort, 2.0f * em);
            ImGui::TableSetupColumn("ID ORDEN", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoSort, 5.6f * em);
            ImGui::TableSetupColumn("PRODUCTO Y CODIGO", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoSort, 14.5f * em);
            ImGui::TableSetupColumn("ENTREGA",
                                    ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_PreferSortAscending,
                                    5.4f * em, 0);
            ImGui::TableSetupColumn("PROCESO",
                                    ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortDescending,
                                    5.6f * em, 1);
            ImGui::TableSetupColumn("HORNO", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoSort, 9.0f * em);
            ImGui::TableSetupColumn("PRIORIDAD",
                                    ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortAscending,
                                    6.0f * em, 2);
            ImGui::TableHeadersRow();

            ImGuiTableSortSpecs* sortSpecs = ImGui::TableGetSortSpecs();
            if (sortSpecs != nullptr && sortSpecs->SpecsDirty)
            {
                if (sortSpecs->SpecsCount > 0)
                {
                    const ImGuiTableColumnSortSpecs& spec = sortSpecs->Specs[0];
                    const int colCrit = static_cast<int>(spec.ColumnUserID);
                    if (colCrit >= 0 && colCrit <= 2)
                    {
                        idxCriterioPlan = colCrit;
                        ordenDescendente = (spec.SortDirection == ImGuiSortDirection_Descending);
                        ultimoTiempoPlanUs = ordenarConDireccion(idxCriterioPlan, idxAlgoPlan, ordenDescendente);
                        ultimoIdxCriterioPlan = idxCriterioPlan;
                        ultimoIdxAlgoPlan = idxAlgoPlan;
                    }
                }
                sortSpecs->SpecsDirty = false;
            }

            for (Designar::nat_t i = 0; i < jornada.size(); ++i)
            {
                const Bakery::TareaProduccion& t = jornada[i];
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::Text("%llu", static_cast<unsigned long long>(i + 1));

                ImGui::TableSetColumnIndex(1);
                if (g_fuentes.mono != nullptr)
                {
                    ImGui::PushFont(g_fuentes.mono);
                }
                ImGui::TextColored(Paleta::PRIMARIO, "%s", t.getIdOrden().c_str());
                if (g_fuentes.mono != nullptr)
                {
                    ImGui::PopFont();
                }

                ImGui::TableSetColumnIndex(2);
                ImGui::Text("%s (%s)",
                            sistema.obtenerNombreSKU(t.getSkuProducto()).c_str(),
                            t.getSkuProducto().c_str());

                ImGui::TableSetColumnIndex(3);
                ImGui::TextUnformatted(t.getHoraEntregaFormateada().c_str());

                ImGui::TableSetColumnIndex(4);
                ImGui::Text("%d min", t.getTiempoTotalProceso());

                ImGui::TableSetColumnIndex(5);
                ImGui::TextUnformatted(t.getTipoHorno().c_str());

                ImGui::TableSetColumnIndex(6);
                if (t.getPrioridad() == 1)
                {
                    dibujarPill("Alta", Paleta::ERROR_FONDO, Paleta::ERROR_TEXTO, g_fuentes.pequenaBold);
                }
                else if (t.getPrioridad() == 2)
                {
                    dibujarPill("Media", Paleta::ALERTA_FONDO, Paleta::ALERTA_TEXTO, g_fuentes.pequenaBold);
                }
                else
                {
                    dibujarPill("Baja", Paleta::EXITO_FONDO, Paleta::EXITO_TEXTO, g_fuentes.pequenaBold);
                }
            }

            ImGui::EndTable();
        }
        terminarTarjeta();
    }

    // =========================================================================
    // PESTANA 7: BENCHMARK COMPARATIVO DE ALGORITMOS (SOLO --tecnico)
    // =========================================================================

    void renderPestanaBenchmark()
    {
        static const int TAMANOS_BENCH[] = {20, 50, 100, 500, 1000};
        static const char* LABELS_TAMANOS[] = {"20 ordenes", "50 ordenes", "100 ordenes", "500 ordenes", "1000 ordenes"};
        static int idxTamBench = 2;
        static int idxCriterioBench = 0;
        static int repsBench = 15;
        static Designar::DynArray<Bakery::ResultadoBenchmark> resultadosBench;
        static bool benchInicializado = false;
        static int ultimoTamGrafico = 100;

        const char* labelsCriterios[] = {
            "Hora de Entrega (Ascendente)",
            "Tiempo de Proceso (Descendente)",
            "Prioridad (1 Alta a 3 Baja)"
        };
        const Bakery::CriterioOrdenamiento criteriosEnum[] = {
            Bakery::CriterioOrdenamiento::HORA_ENTREGA,
            Bakery::CriterioOrdenamiento::TIEMPO_PROCESO,
            Bakery::CriterioOrdenamiento::PRIORIDAD
        };

        if (!benchInicializado)
        {
            resultadosBench = Bakery::ejecutarBenchmarkCompleto(
                TAMANOS_BENCH[idxTamBench], criteriosEnum[idxCriterioBench], repsBench
            );
            ultimoTamGrafico = TAMANOS_BENCH[idxTamBench];
            benchInicializado = true;
        }

        dibujarEncabezadoSeccion(
            "Benchmark Comparativo de Algoritmos",
            "Evaluacion empirica de tiempos entre InsertionSort, MergeSort y QuickSort.",
            "##TipBenchHeader",
            "Benchmark de Algoritmos",
            "Evalua el rendimiento empirico de los metodos de ordenamiento en distintos escenarios.",
            "Motor BenchmarkOrdenamiento (Designar::clock_t)",
            "Genera muestras para n in {20, 50, 100, 500, 1000} en 4 escenarios "
            "(Aleatorio, Casi Ordenado, Ordenado, Inverso) y mide InsertionSort, MergeSort y QuickSort."
        );
        ImGui::Spacing();

        const float em = ImGui::GetFontSize();

        // ---------------------------------------------------------------------
        // TARJETA ANCHO COMPLETO: METRICAS DE RENDIMIENTO (BENCHMARK)
        // ---------------------------------------------------------------------
        comenzarTarjeta("CardMetricasRendimiento", ImVec2(0.0f, 0.0f), false, ImGuiWindowFlags_HorizontalScrollbar);
        if (g_fuentes.subtitulo != nullptr)
        {
            ImGui::PushFont(g_fuentes.subtitulo);
        }
        ImGui::TextColored(Paleta::TEXTO, "Metricas de Rendimiento");
        if (g_fuentes.subtitulo != nullptr)
        {
            ImGui::PopFont();
        }
        ImGui::SameLine();
        iconoInfoTecnica("##TipMetricasBench",
                         "Motor BenchmarkOrdenamiento (Designar::clock_t)",
                         "Genera muestras para n in {20, 50, 100, 500, 1000} en 4 escenarios "
                         "(Aleatorio, Casi Ordenado, Ordenado, Inverso) y mide InsertionSort, MergeSort y QuickSort.");
        ImGui::SameLine();
        char lblMuestra[48];
        std::snprintf(lblMuestra, sizeof(lblMuestra), "n = %d  \xC2\xB7  %d rep.", ultimoTamGrafico, repsBench);
        dibujarPill(lblMuestra, Paleta::SUPERFICIE_CODE, Paleta::TEXTO_CODIGO, g_fuentes.pequenaBold);
        ImGui::Separator();
        ImGui::Spacing();

        comenzarCajaSuave("##BoxControlesBench");
        campoComboAntes("Volumen", "##VolBench", &idxTamBench, LABELS_TAMANOS, 5, 7.8f * em);
        ImGui::SameLine();
        campoComboAntes("Criterio", "##Bench", &idxCriterioBench, labelsCriterios, 3, 12.0f * em);
        ImGui::SameLine();
        campoEnteroAntes("Rep.", "##RepsBench", &repsBench, 5.4f * em);
        repsBench = std::clamp(repsBench, 1, 50);

        if (botonPrimario("Evaluar Muestra"))
        {
            resultadosBench = Bakery::ejecutarBenchmarkCompleto(
                TAMANOS_BENCH[idxTamBench], criteriosEnum[idxCriterioBench], repsBench
            );
            ultimoTamGrafico = TAMANOS_BENCH[idxTamBench];
        }
        ImGui::SameLine();
        if (botonSecundario("Bateria Completa (20..1000)"))
        {
            resultadosBench = Bakery::ejecutarSuiteBenchmark(criteriosEnum[idxCriterioBench], repsBench);
            ultimoTamGrafico = TAMANOS_BENCH[idxTamBench];
        }
        terminarCajaSuave();

        ImGui::Spacing();

        // Tarjetas KPI con el metodo ganador por escenario para ultimoTamGrafico
        struct ResumenGanador {
            Bakery::EstadoLista estado;
            const char* tituloCard;
            double prom = 0.0;
            double min  = 0.0;
            double max  = 0.0;
            Bakery::AlgoritmoOrdenamiento algo = Bakery::AlgoritmoOrdenamiento::INSERTION_SORT;
            bool ok = false;
        };
        ResumenGanador ganadores[4] = {
            {Bakery::EstadoLista::ALEATORIO,     "Carga No Ordenada"},
            {Bakery::EstadoLista::CASI_ORDENADO, "Secuencia Parcial"},
            {Bakery::EstadoLista::ORDENADO,      "Secuencia Ordenada"},
            {Bakery::EstadoLista::INVERSO,       "Secuencia Inversa"}
        };
        for (Designar::nat_t i = 0; i < resultadosBench.size(); ++i)
        {
            const Bakery::ResultadoBenchmark& r = resultadosBench[i];
            if (r.tamano != ultimoTamGrafico)
            {
                continue;
            }
            for (int g = 0; g < 4; ++g)
            {
                if (ganadores[g].estado == r.estado && (!ganadores[g].ok || r.tiempoPromedioUs < ganadores[g].prom))
                {
                    ganadores[g].prom = r.tiempoPromedioUs;
                    ganadores[g].min  = r.tiempoMinimoUs;
                    ganadores[g].max  = r.tiempoMaximoUs;
                    ganadores[g].algo = r.algoritmo;
                    ganadores[g].ok   = true;
                }
            }
        }

        const float anchoCardBench = (ImGui::GetContentRegionAvail().x - 30.0f) * 0.25f;
        for (int g = 0; g < 4; ++g)
        {
            if (g > 0)
            {
                ImGui::SameLine();
            }
            char cardId[32];
            std::snprintf(cardId, sizeof(cardId), "KpiBench_%d", g);
            char valStr[32];
            std::snprintf(valStr, sizeof(valStr), ganadores[g].ok ? "%.4f ms" : "-", ganadores[g].prom * US_A_MS);
            char tipDet[224];
            std::snprintf(tipDet, sizeof(tipDet),
                          "Algoritmo ganador: %s (%s)\nEscenario: %s (n = %d)\nMin: %.4f ms | Prom: %.4f ms | Max: %.4f ms",
                          Bakery::nombreAlgoritmo(ganadores[g].algo).c_str(),
                          nombreAmigableMetodo(ganadores[g].algo),
                          Bakery::nombreEstadoLista(ganadores[g].estado).c_str(),
                          ultimoTamGrafico,
                          ganadores[g].min * US_A_MS,
                          ganadores[g].prom * US_A_MS,
                          ganadores[g].max * US_A_MS);

            dibujarTarjetaKPI(cardId, anchoCardBench, ganadores[g].tituloCard, valStr,
                              ganadores[g].ok ? nombreAmigableMetodo(ganadores[g].algo) : "-",
                              Paleta::EXITO_TEXTO, "Ganador del Escenario", tipDet);
        }

        ImGui::Spacing();
        dibujarGraficoBarrasBenchmark(resultadosBench, ultimoTamGrafico);
        ImGui::Spacing();

        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PushFont(g_fuentes.pequenaBold);
        }
        ImGui::TextColored(Paleta::TEXTO, "Detalle de Tiempos Registrados (Min / Prom / Max en ms)");
        if (g_fuentes.pequenaBold != nullptr)
        {
            ImGui::PopFont();
        }
        ImGui::SameLine();
        iconoInfoTecnica("##TipTablaDetalleBench",
                         "Metricas Consolidadas por Repeticion",
                         "Pase el cursor sobre cualquier metodo para inspeccionar la funcion DeSiGNAR correspondiente. "
                         "La fila resaltada en verde indica el menor promedio del grupo.");

        const float altoDetalle = std::max(8.5f * em, ImGui::GetContentRegionAvail().y - 0.3f * em);
        if (ImGui::BeginTable("TablaDetalleBenchmark", 7,
                              ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_NoBordersInBodyUntilResize |
                              ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY |
                              ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_Resizable,
                              ImVec2(0.0f, altoDetalle)))
        {
            ImGui::TableSetupColumn("n", ImGuiTableColumnFlags_WidthFixed, 3.0f * em);
            ImGui::TableSetupColumn("ESCENARIO", ImGuiTableColumnFlags_WidthFixed, 6.8f * em);
            ImGui::TableSetupColumn("METODO", ImGuiTableColumnFlags_WidthFixed, 9.6f * em);
            ImGui::TableSetupColumn("MIN (ms)", ImGuiTableColumnFlags_WidthFixed, 5.6f * em);
            ImGui::TableSetupColumn("PROM (ms)", ImGuiTableColumnFlags_WidthFixed, 6.0f * em);
            ImGui::TableSetupColumn("MAX (ms)", ImGuiTableColumnFlags_WidthFixed, 5.6f * em);
            ImGui::TableSetupColumn("FACTOR", ImGuiTableColumnFlags_WidthFixed, 4.6f * em);
            ImGui::TableHeadersRow();

            for (Designar::nat_t i = 0; i < resultadosBench.size(); ++i)
            {
                const Bakery::ResultadoBenchmark& r = resultadosBench[i];
                const double mejorGrupo = obtenerMejorPromedioGrupo(resultadosBench, r.tamano, r.estado);
                const bool esGanador = (mejorGrupo >= 0.0 && r.tiempoPromedioUs <= mejorGrupo + 1e-9);

                ImGui::TableNextRow();
                if (esGanador)
                {
                    ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0,
                                           ImGui::ColorConvertFloat4ToU32(Paleta::EXITO_FILA));
                }

                ImGui::TableSetColumnIndex(0);
                ImGui::Text("%d", r.tamano);

                ImGui::TableSetColumnIndex(1);
                ImGui::TextUnformatted(nombreAmigableEscenario(r.estado));
                if (ImGui::IsItemHovered())
                {
                    mostrarTooltipTecnico("Escenario de Prueba", Bakery::nombreEstadoLista(r.estado).c_str());
                }

                ImGui::TableSetColumnIndex(2);
                ImGui::TextColored(esGanador ? Paleta::EXITO_TEXTO : Paleta::TEXTO,
                                   "%s", nombreAmigableMetodo(r.algoritmo));
                if (ImGui::IsItemHovered())
                {
                    mostrarTooltipTecnico(Bakery::nombreAlgoritmo(r.algoritmo).c_str(),
                                          detalleTecnicoMetodo(r.algoritmo));
                }

                ImGui::TableSetColumnIndex(3);
                ImGui::Text("%.4f", r.tiempoMinimoUs * US_A_MS);

                ImGui::TableSetColumnIndex(4);
                ImGui::TextColored(esGanador ? Paleta::EXITO_TEXTO : Paleta::TEXTO, "%.4f", r.tiempoPromedioUs * US_A_MS);

                ImGui::TableSetColumnIndex(5);
                ImGui::Text("%.4f", r.tiempoMaximoUs * US_A_MS);

                ImGui::TableSetColumnIndex(6);
                if (esGanador)
                {
                    ImGui::TextColored(Paleta::EXITO_TEXTO, "1.00x");
                }
                else if (mejorGrupo > 0.0)
                {
                    ImGui::Text("%.2fx", r.tiempoPromedioUs / mejorGrupo);
                }
                else
                {
                    ImGui::TextUnformatted("-");
                }
            }

            ImGui::EndTable();
        }
        terminarTarjeta();
    }

    // =========================================================================
    // BARRA SUPERIOR, NAVEGACION POR PILLS Y MARCO PRINCIPAL
    // =========================================================================

    void renderizarFramePanaderia(
        ImGuiIO& io,
        SistemaPanaderia& sistema,
        char* skuBusquedaPos,
        size_t skuBusquedaPosTam,
        bool& busquedaPosEjecutada)
    {
        static int pestanaActiva = 0;
        static std::string estadoPersistencia = "Sincronizado";

        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(io.DisplaySize);
        const ImGuiWindowFlags flagsPanel =
            ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoCollapse;

        ImGui::Begin("BakerySystemMain", nullptr, flagsPanel);

        const float em = ImGui::GetFontSize();
        const ImGuiStyle& style = ImGui::GetStyle();
        ImDrawList* dlMain = ImGui::GetWindowDrawList();
        const int totalTabs = g_modoTecnico ? 7 : 6;
        constexpr const char* ID_MODAL_ATAJOS = "Atajos de Teclado y Accesibilidad";

        // ---------------------------------------------------------------------
        // ATAJOS GLOBALES DE TECLADO (NAVEGACION, GUARDADO, ZOOM Y AYUDA F1)
        // ---------------------------------------------------------------------
        bool abrirPorF1 = false;
        const bool modalAtajosAbierto = ImGui::IsPopupOpen(ID_MODAL_ATAJOS);
        if (!modalAtajosAbierto && ImGui::IsKeyPressed(ImGuiKey_F1, false))
        {
            ImGui::OpenPopup(ID_MODAL_ATAJOS);
            abrirPorF1 = true;
        }
        else if (!modalAtajosAbierto && io.KeyCtrl)
        {
            const ImGuiKey teclasTabs[7] = {
                ImGuiKey_1, ImGuiKey_2, ImGuiKey_3, ImGuiKey_4,
                ImGuiKey_5, ImGuiKey_6, ImGuiKey_7
            };
            for (int t = 0; t < totalTabs; ++t)
            {
                if (ImGui::IsKeyPressed(teclasTabs[t], false))
                {
                    ImGui::SetWindowFocus("BakerySystemMain");
                    pestanaActiva = t;
                    break;
                }
            }
            if (ImGui::IsKeyPressed(ImGuiKey_S, false))
            {
                if (sistema.guardarDatosJSON(RUTA_PERSISTENCIA_JSON))
                {
                    estadoPersistencia = "Guardado";
                }
            }
            else if (ImGui::IsKeyPressed(ImGuiKey_R, false))
            {
                if (sistema.cargarDatosJSON(RUTA_PERSISTENCIA_JSON))
                {
                    estadoPersistencia = "Recargado";
                }
            }
            else if (ImGui::IsKeyPressed(ImGuiKey_Equal, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadAdd, false))
            {
                io.FontGlobalScale = std::min(1.65f, io.FontGlobalScale + 0.10f);
            }
            else if (ImGui::IsKeyPressed(ImGuiKey_Minus, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadSubtract, false))
            {
                io.FontGlobalScale = std::max(0.85f, io.FontGlobalScale - 0.10f);
            }
            else if (ImGui::IsKeyPressed(ImGuiKey_0, false) || ImGui::IsKeyPressed(ImGuiKey_Keypad0, false))
            {
                io.FontGlobalScale = 1.0f;
            }
        }

        // ---------------------------------------------------------------------
        // BARRA SUPERIOR DE MARCA, ZOOM Y PERSISTENCIA (SIN CHILD ANIDADO)
        // ---------------------------------------------------------------------
        {
            const float anchoTarjeta = ImGui::GetContentRegionAvail().x;
            const float padCardX = 14.0f;
            const float padCardY = 10.0f;
            const ImVec2 cardPos = ImGui::GetCursorScreenPos();

            dlMain->ChannelsSplit(2);
            dlMain->ChannelsSetCurrent(1);

            ImGui::SetCursorScreenPos(ImVec2(cardPos.x + padCardX, cardPos.y + padCardY));
            ImGui::BeginGroup();

            // Emblema circular artesanal
            const ImVec2 pLogo = ImGui::GetCursorScreenPos();
            const float logoSz = em * 1.9f;
            ImGui::Dummy(ImVec2(logoSz, logoSz));
            const ImVec2 cLogo(pLogo.x + logoSz * 0.5f, pLogo.y + logoSz * 0.5f);
            dlMain->AddCircleFilled(cLogo, logoSz * 0.48f, ImGui::ColorConvertFloat4ToU32(Paleta::PRIMARIO), 24);
            ImFont* fLogo = (g_fuentes.subtitulo != nullptr) ? g_fuentes.subtitulo : ImGui::GetFont();
            const ImVec2 tLogoSz = fLogo->CalcTextSizeA(fLogo->FontSize, FLT_MAX, 0.0f, "B");
            dlMain->AddText(fLogo, fLogo->FontSize,
                            ImVec2(cLogo.x - tLogoSz.x * 0.5f, cLogo.y - tLogoSz.y * 0.52f),
                            ImGui::ColorConvertFloat4ToU32(Paleta::BLANCO), "B");

            ImGui::SameLine();
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 3.0f);
            if (g_fuentes.subtitulo != nullptr)
            {
                ImGui::PushFont(g_fuentes.subtitulo);
            }
            ImGui::TextColored(Paleta::TEXTO, "Bakery System");
            if (g_fuentes.subtitulo != nullptr)
            {
                ImGui::PopFont();
            }

            ImGui::SameLine();
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5.0f);
            ImGui::TextColored(Paleta::TEXTO_SUAVE, "Panaderia Artesanal");
            if (g_modoTecnico)
            {
                ImGui::SameLine();
                ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 2.0f);
                dibujarPill("Modo Tecnico", Paleta::ALERTA_FONDO, Paleta::ALERTA_TEXTO, g_fuentes.pequenaBold, true);
            }
            const float xFinMarca = ImGui::GetItemRectMax().x;

            char lblZoom[24];
            std::snprintf(lblZoom, sizeof(lblZoom), "%.0f%%", io.FontGlobalScale * 100.0f);

            ImFont* fPill = (g_fuentes.pequenaBold != nullptr) ? g_fuentes.pequenaBold : ImGui::GetFont();
            ImGui::PushFont(fPill);
            const float wPill = ImGui::CalcTextSize(estadoPersistencia.c_str()).x + 30.0f;
            ImGui::PopFont();

            const float wZoomMenos = ImGui::CalcTextSize("A-").x + style.FramePadding.x * 2.0f;
            const float wZoomPct   = ImGui::CalcTextSize(lblZoom).x + style.FramePadding.x * 2.0f;
            const float wZoomMas   = ImGui::CalcTextSize("A+").x + style.FramePadding.x * 2.0f;
            const float wRecargar  = ImGui::CalcTextSize("Recargar").x + style.FramePadding.x * 2.0f;
            const float wGuardar   = ImGui::CalcTextSize("Guardar").x + style.FramePadding.x * 2.0f;
            const float anchoDer   = wZoomMenos + wZoomPct + wZoomMas + wPill + wRecargar + wGuardar + style.ItemSpacing.x * 5.0f + 24.0f;

            const float rightEdge = cardPos.x + anchoTarjeta - padCardX;
            const float xTarget   = rightEdge - anchoDer;
            if (xTarget > xFinMarca + 16.0f)
            {
                ImGui::SameLine(xTarget - ImGui::GetWindowPos().x);
            }

            if (botonSecundario("A-"))
            {
                io.FontGlobalScale = std::max(0.85f, io.FontGlobalScale - 0.10f);
            }
            ImGui::SameLine();
            if (botonSecundario(lblZoom))
            {
                io.FontGlobalScale = 1.0f;
            }
            ImGui::SameLine();
            if (botonSecundario("A+"))
            {
                io.FontGlobalScale = std::min(1.65f, io.FontGlobalScale + 0.10f);
            }

            ImGui::SameLine();
            dibujarPill(estadoPersistencia.c_str(), Paleta::EXITO_FONDO, Paleta::EXITO_TEXTO, g_fuentes.pequenaBold, true);
            if (ImGui::IsItemHovered())
            {
                if (g_modoTecnico)
                {
                    std::string tipJson = "Archivo persistente: " + RUTA_PERSISTENCIA_JSON +
                                          "\nSerializador JSON propio en C++17 (src/SistemaPanaderia.cpp).";
                    mostrarTooltipTecnico("Persistencia de Datos JSON", tipJson.c_str());
                }
                else
                {
                    mostrarTooltip("Guardado Automatico",
                                   "Los cambios en ventas, productos, recetas, lotes e inventario se guardan automaticamente.\n"
                                   "Use 'Guardar' o 'Recargar' si desea forzar una copia o restaurar el estado guardado.",
                                   false);
                }
            }

            ImGui::SameLine();
            if (botonSecundario("Recargar"))
            {
                if (sistema.cargarDatosJSON(RUTA_PERSISTENCIA_JSON))
                {
                    estadoPersistencia = "Recargado";
                }
            }
            ImGui::SameLine();
            if (botonSecundario("Guardar"))
            {
                if (sistema.guardarDatosJSON(RUTA_PERSISTENCIA_JSON))
                {
                    estadoPersistencia = "Guardado";
                }
            }

            ImGui::EndGroup();

            const ImVec2 grpMax = ImGui::GetItemRectMax();
            const ImVec2 cardMax(cardPos.x + anchoTarjeta, grpMax.y + padCardY);
            dlMain->ChannelsSetCurrent(0);
            dlMain->AddRectFilled(cardPos, cardMax, ImGui::ColorConvertFloat4ToU32(Paleta::TARJETA), 12.0f);
            dlMain->AddRect(cardPos, cardMax, ImGui::ColorConvertFloat4ToU32(Paleta::BORDE), 12.0f);
            dlMain->ChannelsMerge();

            ImGui::SetCursorScreenPos(ImVec2(cardPos.x, cardMax.y));
            ImGui::Dummy(ImVec2(anchoTarjeta, 0.0f));
        }

        ImGui::Spacing();

        // ---------------------------------------------------------------------
        // BARRA DE NAVEGACION POR PILLS (6 MODULOS O 7 EN MODO --tecnico)
        // ---------------------------------------------------------------------
        const char* titulosTabs[7] = {
            "1. Punto de Venta (POS)",
            "2. Catalogo y Recetas",
            "3. Cocina y Produccion",
            "4. Lotes y Perecederos",
            "5. Inventario y Movimientos",
            "6. Planificacion de Produccion",
            "7. Benchmark de Algoritmos"
        };
        if (pestanaActiva >= totalTabs)
        {
            pestanaActiva = 0;
        }

        {
            const float anchoTarjeta = ImGui::GetContentRegionAvail().x;
            const float padCardX = 14.0f;
            const float padCardY = 9.0f;
            const ImVec2 cardPos = ImGui::GetCursorScreenPos();
            const float limiteDer = cardPos.x + anchoTarjeta - padCardX;

            dlMain->ChannelsSplit(2);
            dlMain->ChannelsSetCurrent(1);

            ImGui::SetCursorScreenPos(ImVec2(cardPos.x + padCardX, cardPos.y + padCardY));
            ImGui::BeginGroup();

            if (g_fuentes.pequenaBold != nullptr)
            {
                ImGui::PushFont(g_fuentes.pequenaBold);
            }
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(11.0f, 8.0f));

            const bool hayPopupAbierto = ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
            float lineaX = cardPos.x + padCardX;

            for (int t = 0; t < totalTabs; ++t)
            {
                const float btnW = ImGui::CalcTextSize(titulosTabs[t]).x + 22.0f;
                if (t > 0)
                {
                    if (lineaX + style.ItemSpacing.x + btnW <= limiteDer)
                    {
                        ImGui::SameLine();
                        lineaX += style.ItemSpacing.x + btnW;
                    }
                    else
                    {
                        lineaX = cardPos.x + padCardX + btnW;
                    }
                }
                else
                {
                    lineaX += btnW;
                }

                const bool activo = (t == pestanaActiva);
                ImGui::PushStyleColor(ImGuiCol_Button,        activo ? Paleta::PRIMARIO        : Paleta::TARJETA);
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, activo ? Paleta::PRIMARIO_HOVER  : Paleta::SUPERFICIE_BAJA);
                ImGui::PushStyleColor(ImGuiCol_ButtonActive,  activo ? Paleta::PRIMARIO_ACTIVO : Paleta::SUPERFICIE_TABLA);
                ImGui::PushStyleColor(ImGuiCol_Text,          activo ? Paleta::BLANCO          : Paleta::TEXTO_SUAVE);
                ImGui::PushStyleColor(ImGuiCol_Border,        activo ? Paleta::PRIMARIO        : Paleta::TARJETA);

                bool clickTab = ImGui::Button(titulosTabs[t]);
                if (!hayPopupAbierto &&
                    ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) &&
                    ImGui::IsMouseClicked(ImGuiMouseButton_Left))
                {
                    clickTab = true;
                }
                ImGui::PopStyleColor(5);

                if (clickTab && pestanaActiva != t)
                {
                    ImGui::SetWindowFocus("BakerySystemMain");
                    pestanaActiva = t;
                }
            }

            ImGui::PopStyleVar();
            if (g_fuentes.pequenaBold != nullptr)
            {
                ImGui::PopFont();
            }

            ImGui::EndGroup();

            const ImVec2 grpMax = ImGui::GetItemRectMax();
            const ImVec2 cardMax(cardPos.x + anchoTarjeta, grpMax.y + padCardY);
            dlMain->ChannelsSetCurrent(0);
            dlMain->AddRectFilled(cardPos, cardMax, ImGui::ColorConvertFloat4ToU32(Paleta::TARJETA), 12.0f);
            dlMain->AddRect(cardPos, cardMax, ImGui::ColorConvertFloat4ToU32(Paleta::BORDE), 12.0f);
            dlMain->ChannelsMerge();

            ImGui::SetCursorScreenPos(ImVec2(cardPos.x, cardMax.y));
            ImGui::Dummy(ImVec2(anchoTarjeta, 0.0f));
        }

        ImGui::Spacing();

        // ---------------------------------------------------------------------
        // CONTENIDO PRINCIPAL DE LA VISTA ACTIVA
        // ---------------------------------------------------------------------
        const float altoPie = 2.4f * em;
        const float altoContenido = std::max(180.0f, ImGui::GetContentRegionAvail().y - altoPie);
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Paleta::FONDO_LIENZO);
        ImGui::BeginChild("AreaContenidoPrincipal", ImVec2(0.0f, altoContenido), ImGuiChildFlags_None);
        switch (pestanaActiva)
        {
            case 0:
                renderPestanaPOS(sistema, skuBusquedaPos, skuBusquedaPosTam, busquedaPosEjecutada);
                break;
            case 1:
                renderPestanaCatalogoYRecetas(sistema);
                break;
            case 2:
                renderPestanaCocina(sistema);
                break;
            case 3:
                renderPestanaTrazabilidadYPerecederos(sistema);
                break;
            case 4:
                renderPestanaKardex(sistema);
                break;
            case 5:
                renderPestanaPlanificacion(sistema);
                break;
            case 6:
                if (g_modoTecnico)
                {
                    renderPestanaBenchmark();
                }
                break;
        }
        ImGui::EndChild();
        ImGui::PopStyleColor();

        // ---------------------------------------------------------------------
        // PIE DE APLICACION Y GUIA DE ATAJOS (F1)
        // ---------------------------------------------------------------------
        ImGui::Separator();
        if (g_fuentes.pequena != nullptr)
        {
            ImGui::PushFont(g_fuentes.pequena);
        }
        const char* guiaAtajosPie = g_modoTecnico
            ? "Bakery System \xC2\xA9 2026  \xC2\xB7  Tab: Navegar \xC2\xB7 Ctrl+1..7: Modulos \xC2\xB7 Ctrl+S: Guardar"
            : "Bakery System \xC2\xA9 2026  \xC2\xB7  Tab: Navegar \xC2\xB7 Ctrl+1..6: Modulos \xC2\xB7 Ctrl+S: Guardar";
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(Paleta::TEXTO_SUAVE, "%s", guiaAtajosPie);
        const float finIzqPie = ImGui::GetItemRectMax().x;

        const float wBtnAtajos = ImGui::CalcTextSize("Atajos (F1)").x + style.FramePadding.x * 2.0f;
        const float wActivoPie = ImGui::CalcTextSize("Sistema Activo").x;
        const float wDerPie    = wBtnAtajos + style.ItemSpacing.x + wActivoPie + 8.0f;
        const float xDerPie    = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x - wDerPie;
        if (xDerPie > finIzqPie + 12.0f)
        {
            ImGui::SameLine(xDerPie - ImGui::GetWindowPos().x);
        }
        else
        {
            ImGui::SameLine();
        }
        if (botonSecundario("Atajos (F1)"))
        {
            ImGui::OpenPopup(ID_MODAL_ATAJOS);
        }
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(Paleta::EXITO_TEXTO, "Sistema Activo");
        if (g_fuentes.pequena != nullptr)
        {
            ImGui::PopFont();
        }

        // Modal de atajos de teclado y accesibilidad
        ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        bool modalAbierto = true;
        if (ImGui::BeginPopupModal(ID_MODAL_ATAJOS, &modalAbierto, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::TextColored(Paleta::TEXTO_SUAVE,
                               "Puede operar todo el sistema utilizando unicamente el teclado:");
            ImGui::Spacing();

            if (ImGui::BeginTable("TablaAtajosTeclado", 2,
                                  ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg |
                                  ImGuiTableFlags_SizingFixedFit))
            {
                ImGui::TableSetupColumn("ATAJO", ImGuiTableColumnFlags_WidthFixed, 13.0f * em);
                ImGui::TableSetupColumn("ACCION", ImGuiTableColumnFlags_WidthFixed, 29.0f * em);
                ImGui::TableHeadersRow();

                const char* rangoModsKey = g_modoTecnico ? "Ctrl + 1 .. 7" : "Ctrl + 1 .. 6";
                struct FilaAtajo { const char* tecla; const char* accion; };
                const FilaAtajo filasAtajos[] = {
                    {"Tab / Shift+Tab",        "Mover el foco entre campos, botones e iconos de ayuda (?)"},
                    {"Flechas / Espacio / Enter", "Desplazarse, abrir listas y activar el control enfocado"},
                    {"Izq / Der / Inicio / Fin", "Ajustar sliders (mantenga Shift para pasos amplios)"},
                    {rangoModsKey,             "Cambiar directamente entre modulos principales"},
                    {"Ctrl + F",               "Enfocar la busqueda rapida en Punto de Venta (POS)"},
                    {"RePag / AvPag",          "Cambiar de pagina en el catalogo de Punto de Venta"},
                    {"Ctrl + S / Ctrl + R",    "Guardar o recargar los datos del sistema"},
                    {"Ctrl + '+' / '-' / '0'", "Aumentar, reducir o restablecer el tamano de texto"},
                    {"F1 / Esc",               "Abrir o cerrar esta guia de atajos"}
                };
                for (const auto& fila : filasAtajos)
                {
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    if (g_fuentes.mono != nullptr)
                    {
                        ImGui::PushFont(g_fuentes.mono);
                    }
                    ImGui::TextColored(Paleta::PRIMARIO, "%s", fila.tecla);
                    if (g_fuentes.mono != nullptr)
                    {
                        ImGui::PopFont();
                    }
                    ImGui::TableSetColumnIndex(1);
                    ImGui::TextUnformatted(fila.accion);
                }
                ImGui::EndTable();
            }

            ImGui::Spacing();
            if (botonPrimario("Cerrar (Esc)") ||
                ImGui::IsKeyPressed(ImGuiKey_Escape, false) ||
                (!abrirPorF1 && ImGui::IsKeyPressed(ImGuiKey_F1, false)))
            {
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        ImGui::End();
    }
} // namespace

#ifdef _WIN32
struct WGL_WindowData { HDC hDC; };

static HGLRC          g_hRC = nullptr;
static WGL_WindowData g_MainWindow = {nullptr};
static int            g_Width = 1360;
static int            g_Height = 860;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

static bool CreateDeviceWGL(HWND hWnd, WGL_WindowData* data)
{
    HDC hDc = ::GetDC(hWnd);
    PIXELFORMATDESCRIPTOR pfd = {0};
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;

    const int pf = ::ChoosePixelFormat(hDc, &pfd);
    if (pf == 0)
    {
        ::ReleaseDC(hWnd, hDc);
        return false;
    }
    if (::SetPixelFormat(hDc, pf, &pfd) == FALSE)
    {
        ::ReleaseDC(hWnd, hDc);
        return false;
    }
    ::ReleaseDC(hWnd, hDc);

    data->hDC = ::GetDC(hWnd);
    if (!g_hRC)
    {
        g_hRC = wglCreateContext(data->hDC);
    }
    return g_hRC != nullptr;
}

static void CleanupDeviceWGL(HWND hWnd, WGL_WindowData* data)
{
    wglMakeCurrent(nullptr, nullptr);
    if (data->hDC != nullptr)
    {
        ::ReleaseDC(hWnd, data->hDC);
        data->hDC = nullptr;
    }
}

static LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
    {
        return true;
    }

    switch (msg)
    {
        case WM_SIZE:
            if (wParam != SIZE_MINIMIZED)
            {
                g_Width = LOWORD(lParam);
                g_Height = HIWORD(lParam);
            }
            return 0;
        case WM_SYSCOMMAND:
            if ((wParam & 0xfff0) == SC_KEYMENU)
            {
                return 0;
            }
            break;
        case WM_DESTROY:
            ::PostQuitMessage(0);
            return 0;
    }
    return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}
#endif

int main(int argc, char* argv[])
{
    for (int i = 1; i < argc; ++i)
    {
        if (std::strcmp(argv[i], "--tecnico") == 0)
        {
            g_modoTecnico = true;
        }
    }

    // =========================================================================
    // 1. INICIALIZACION UNIFICADA CON PERSISTENCIA JSON
    // =========================================================================
    SistemaPanaderia sistema;
    sistema.inicializarConPersistencia(RUTA_PERSISTENCIA_JSON);

    char skuBusquedaPos[64] = "PAN-JAM-001";
    const auto& listaInicial = sistema.obtenerListaProductos();
    if (!listaInicial.is_empty() && listaInicial[0] != nullptr)
    {
        std::snprintf(skuBusquedaPos, sizeof(skuBusquedaPos), "%s", listaInicial[0]->getSKU().c_str());
    }
    bool busquedaPosEjecutada = true;

#ifdef _WIN32
    // =========================================================================
    // 2. VENTANA NATIVA WINDOWS (WIN32 + WGL OPENGL3, SIN DEPENDENCIAS EXTERNAS)
    // =========================================================================
    WNDCLASSEXW wc = {
        sizeof(wc), CS_OWNDC, WndProc, 0L, 0L, GetModuleHandle(nullptr),
        nullptr, nullptr, nullptr, nullptr, L"BakerySystemGUI", nullptr
    };
    ::RegisterClassExW(&wc);
    HWND hwnd = ::CreateWindowW(
        wc.lpszClassName,
        L"Bakery System - Panaderia Artesanal",
        WS_OVERLAPPEDWINDOW,
        80, 60, g_Width, g_Height,
        nullptr, nullptr, wc.hInstance, nullptr
    );
    if (hwnd == nullptr)
    {
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    if (!CreateDeviceWGL(hwnd, &g_MainWindow))
    {
        CleanupDeviceWGL(hwnd, &g_MainWindow);
        ::DestroyWindow(hwnd);
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }
    wglMakeCurrent(g_MainWindow.hDC, g_hRC);

    ::ShowWindow(hwnd, SW_SHOWDEFAULT);
    ::UpdateWindow(hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    configurarTipografiaLegible(io);
    aplicarEstiloPanaderia();

    ImGui_ImplWin32_InitForOpenGL(hwnd);
    ImGui_ImplOpenGL3_Init("#version 130");

    // =========================================================================
    // 3. BUCLE PRINCIPAL DE RENDERIZADO WIN32
    // =========================================================================
    bool ejecutando = true;
    while (ejecutando)
    {
        MSG msg;
        while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE))
        {
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
            if (msg.message == WM_QUIT)
            {
                ejecutando = false;
            }
        }
        if (!ejecutando)
        {
            break;
        }
        if (::IsIconic(hwnd))
        {
            ::Sleep(10);
            continue;
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        renderizarFramePanaderia(
            io, sistema, skuBusquedaPos, sizeof(skuBusquedaPos), busquedaPosEjecutada
        );

        ImGui::Render();
        glViewport(0, 0, g_Width, g_Height);
        glClearColor(0.992f, 0.976f, 0.953f, 1.00f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        ::SwapBuffers(g_MainWindow.hDC);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceWGL(hwnd, &g_MainWindow);
    wglDeleteContext(g_hRC);
    ::DestroyWindow(hwnd);
    ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
#else
    // =========================================================================
    // 2. VENTANA LINUX / MACOS (SDL2 + OPENGL3 + DEAR IMGUI)
    // =========================================================================
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0)
    {
        std::cerr << "[ERROR] No se pudo inicializar SDL2: " << SDL_GetError() << "\n";
        return 1;
    }

#if defined(__APPLE__)
    const char* glslVersion = "#version 150";
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
#else
    const char* glslVersion = "#version 130";
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif

    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

    SDL_WindowFlags windowFlags = static_cast<SDL_WindowFlags>(
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI
    );
    SDL_Window* window = SDL_CreateWindow(
        "Bakery System - Panaderia Artesanal",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        1360,
        860,
        windowFlags
    );

    if (window == nullptr)
    {
        std::cerr << "[ERROR] No se pudo crear la ventana SDL2: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    if (glContext == nullptr)
    {
        std::cerr << "[ERROR] No se pudo crear el contexto OpenGL en SDL2: " << SDL_GetError() << "\n";
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    if (SDL_GL_MakeCurrent(window, glContext) != 0)
    {
        std::cerr << "[ERROR] No se pudo activar el contexto OpenGL: " << SDL_GetError() << "\n";
        SDL_GL_DeleteContext(glContext);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_GL_SetSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    configurarTipografiaLegible(io);
    aplicarEstiloPanaderia();

    ImGui_ImplSDL2_InitForOpenGL(window, glContext);
    ImGui_ImplOpenGL3_Init(glslVersion);

    // =========================================================================
    // 3. BUCLE PRINCIPAL DE RENDERIZADO SDL2 (60 FPS)
    // =========================================================================
    bool ejecutando = true;
    while (ejecutando)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT)
            {
                ejecutando = false;
            }
            if (event.type == SDL_WINDOWEVENT &&
                event.window.event == SDL_WINDOWEVENT_CLOSE &&
                event.window.windowID == SDL_GetWindowID(window))
            {
                ejecutando = false;
            }
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        renderizarFramePanaderia(
            io, sistema, skuBusquedaPos, sizeof(skuBusquedaPos), busquedaPosEjecutada
        );

        ImGui::Render();
        glViewport(0, 0, static_cast<int>(io.DisplaySize.x), static_cast<int>(io.DisplaySize.y));
        glClearColor(0.992f, 0.976f, 0.953f, 1.00f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();

    SDL_GL_DeleteContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();
#endif

    sistema.guardarDatosJSON(RUTA_PERSISTENCIA_JSON);
    return 0;
}
