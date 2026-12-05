#include "app/board_art.h"

#include "Path.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>
#include <vector>

namespace knect4::app::art
{

namespace
{

using reckless::gfx::Color;
using reckless::gfx::Gradient;
using reckless::gfx::Path;

constexpr Color kBlack{0xff000000u}; ///< Shadow, at an alpha.
constexpr Color kWhite{0xffffffffu}; ///< Light, at an alpha.

/**
 * @param center A circle's center.
 * @param radius Its radius.
 * @return The square it fills.
 */
RectF Circle(PointF center, float radius) noexcept
{
    return RectF{center.x - radius, center.y - radius, 2.0f * radius, 2.0f * radius};
}

/**
 * A linear blend from `from` to `to`, with stops between.
 * @param from Where it starts.
 * @param from_color Its color there.
 * @param to Where it ends.
 * @param to_color Its color there.
 * @param stops The stops between, as proportions of the way.
 * @return The gradient.
 */
Gradient Linear(PointF from, Color from_color, PointF to, Color to_color,
                std::vector<std::pair<float, Color>> stops = {})
{
    return Gradient{from_color, from, to_color, to, false, std::move(stops)};
}

/**
 * A radial blend from `center` out to `radius`.
 * @param center Its center.
 * @param center_color Its color there.
 * @param radius How far it reaches.
 * @param rim_color Its color there and beyond.
 * @param stops The stops between.
 * @return The gradient.
 */
Gradient Radial(PointF center, Color center_color, float radius, Color rim_color,
                std::vector<std::pair<float, Color>> stops = {})
{
    return Gradient{center_color, center, rim_color, PointF{center.x + radius, center.y}, true, std::move(stops)};
}

/**
 * A ring lit as an edge is: `lit` toward the upper left, `unlit` toward the lower right.
 * @param c The canvas.
 * @param center Its center.
 * @param radius The ring's middle.
 * @param thickness Its width.
 * @param lit Its color where the light falls.
 * @param unlit Its color opposite.
 */
void LitRing(reckless::gfx::Canvas &c, PointF center, float radius, float thickness, Color lit, Color unlit)
{
    c.SetGradient(Linear({center.x - radius * 0.7f, center.y - radius * 0.7f}, lit,
                         {center.x + radius * 0.7f, center.y + radius * 0.7f}, unlit));
    c.DrawEllipse(Circle(center, radius), thickness);
}

/**
 * A puck's mark, pressed into its face: dark, with the light along its lower edge.
 * @param c The canvas.
 * @param center The puck's center.
 * @param radius Its radius.
 * @param colors Its colors and mark.
 */
void DrawMark(reckless::gfx::Canvas &c, PointF center, float radius, const theme::PuckColors &colors)
{
    Path mark;
    if (colors.mark == theme::Mark::kCross)
    {
        const float arm = 0.36f * radius;
        const float bar = 0.11f * radius;
        mark.AddRect(RectF{center.x - arm, center.y - bar, 2.0f * arm, 2.0f * bar});
        mark.AddRect(RectF{center.x - bar, center.y - arm, 2.0f * bar, 2.0f * arm});
    }
    else
    {
        const float outer = 0.42f * radius;
        const float inner = 0.17f * radius;
        for (int point = 0; point != 10; ++point)
        {
            const float angle = static_cast<float>(-std::numbers::pi / 2.0 + point * std::numbers::pi / 5.0);
            const float reach = point % 2 == 0 ? outer : inner;
            const float x     = center.x + reach * std::cos(angle);
            const float y     = center.y + reach * std::sin(angle);
            if (point == 0)
            {
                mark.MoveTo(x, y);
            }
            else
            {
                mark.LineTo(x, y);
            }
        }
        mark.Close();
    }
    c.SetColor(colors.light.WithAlpha(0.6f));
    c.FillPath(mark, reckless::gfx::Affine::Translation(0.6f, 1.0f));
    c.SetColor(colors.shade.WithAlpha(0.9f));
    c.FillPath(mark);
}

} // namespace

int Layout::ColumnAt(float x) const noexcept
{
    if (x < kFrameLeft || x >= kFrameLeft + FrameWidth())
    {
        return -1;
    }
    const int column = static_cast<int>(std::floor((x - kFrameLeft - kFrameMargin) / kPitch));
    return std::clamp(column, 0, columns_ - 1);
}

void DrawPuck(reckless::gfx::Canvas &c, PointF center, float radius, const theme::PuckColors &colors, bool has_mark)
{
    const float r = radius;
    // The body: a disc lit from the upper left.
    c.SetGradient(Radial({center.x - 0.35f * r, center.y - 0.4f * r}, colors.light, 1.35f * r, colors.shade,
                         {{0.45f, colors.body}}));
    c.FillEllipse(Circle(center, r));
    // The raised rim catches the light at the upper left and falls into shade at the lower right.
    LitRing(c, center, 0.88f * r, 0.17f * r, colors.light, colors.shade);
    // The face inside it is set down a step: its edge in shade where the rim's is lit.
    c.SetColor(colors.body.Darker(0.06f));
    c.FillEllipse(Circle(center, 0.785f * r));
    LitRing(c, center, 0.775f * r, 0.05f * r, colors.shade.WithAlpha(0.8f), colors.light.WithAlpha(0.7f));
    // Two grooves pressed into the face, each a dark line with the light along its lower lip.
    for (const float groove : {0.56f, 0.34f})
    {
        c.SetColor(colors.shade.WithAlpha(0.55f));
        c.DrawEllipse(Circle(center, groove * r), 1.4f);
        c.SetColor(colors.light.WithAlpha(0.35f));
        c.DrawEllipse(Circle({center.x + 0.4f, center.y + 0.9f}, groove * r), 0.9f);
    }
    if (has_mark)
    {
        DrawMark(c, center, r, colors);
    }
    // A gloss on the plastic, and the edge.
    const PointF gloss{center.x - 0.38f * r, center.y - 0.45f * r};
    c.SetGradient(Radial(gloss, kWhite.WithAlpha(0.45f), 0.5f * r, kWhite.WithAlpha(0.0f)));
    c.FillEllipse(Circle(gloss, 0.5f * r));
    c.SetColor(colors.shade.WithAlpha(0.7f));
    c.DrawEllipse(Circle(center, r - 0.5f), 1.0f);
}

void DrawTableShadow(reckless::gfx::Canvas &c, const Layout &layout)
{
    const reckless::gfx::ScopedState state(c);
    const float                      width = layout.DesignWidth();
    const PointF                     center{width / 2.0f, layout.FrameBottom() + 50.0f};
    // A circle's soft shadow squashed flat: an ellipse as wide as the stand.
    c.AddTransform(reckless::gfx::Affine::Scale(1.0f, 34.0f / width, center.x, center.y));
    c.SetGradient(
        Radial(center, kBlack.WithAlpha(0.5f), width / 2.0f, kBlack.WithAlpha(0.0f), {{0.6f, kBlack.WithAlpha(0.3f)}}));
    c.FillEllipse(Circle(center, width / 2.0f));
}

void DrawFrame(reckless::gfx::Canvas &c, const Layout &layout, float slide)
{
    const RectF frame = layout.Frame();
    Path        plastic;
    plastic.AddRoundedRect(frame, 16.0f);
    for (int column = 0; column != layout.columns(); ++column)
    {
        for (int row = 0; row != layout.rows(); ++row)
        {
            plastic.AddEllipse(Circle(
                {layout.ColumnX(static_cast<float>(column)), layout.RowY(static_cast<float>(row))}, kHoleRadius));
        }
    }
    plastic.SetFillRule(Path::FillRule::kEvenOdd);

    // The plastic, lit from above.
    c.SetGradient(Linear({0.0f, frame.y()}, theme::kBoardLight, {0.0f, frame.bottom()}, theme::kBoardDark,
                         {{0.4f, theme::kBoardMid}}));
    c.FillPath(plastic);
    {
        // A sheen across its upper part.
        const reckless::gfx::ScopedState state(c);
        c.ClipToPath(plastic);
        c.SetGradient(
            Linear({0.0f, frame.y()}, kWhite.WithAlpha(0.22f), {0.0f, frame.y() + 90.0f}, kWhite.WithAlpha(0.0f)));
        c.FillRect(RectF{frame.x(), frame.y(), frame.width(), 90.0f});
    }

    // Each hole: the frame's thickness casting a shadow down into it, onto the puck behind, and its edge bevelled.
    for (int column = 0; column != layout.columns(); ++column)
    {
        for (int row = 0; row != layout.rows(); ++row)
        {
            const PointF center{layout.ColumnX(static_cast<float>(column)), layout.RowY(static_cast<float>(row))};
            {
                const reckless::gfx::ScopedState state(c);
                Path                             hole;
                hole.AddEllipse(Circle(center, kHoleRadius));
                c.ClipToPath(hole);
                Path shadow;
                shadow.AddEllipse(Circle(center, kHoleRadius));
                shadow.AddEllipse(Circle({center.x + 2.5f, center.y + 8.0f}, kHoleRadius));
                shadow.SetFillRule(Path::FillRule::kEvenOdd);
                c.SetColor(kBlack.WithAlpha(0.34f));
                c.FillPath(shadow);
            }
            c.SetGradient(Linear({center.x, center.y - kHoleRadius}, kBlack.WithAlpha(0.6f),
                                 {center.x, center.y + kHoleRadius}, kWhite.WithAlpha(0.45f),
                                 {{0.5f, theme::kBoardMid.WithAlpha(0.6f)}}));
            c.DrawEllipse(Circle(center, kHoleRadius - 1.6f), 3.6f);
        }
    }

    // The slots along the top the pucks drop through.
    for (int column = 0; column != layout.columns(); ++column)
    {
        const float x = layout.ColumnX(static_cast<float>(column));
        c.SetColor(kBlack.WithAlpha(0.6f));
        c.FillRoundedRect(RectF{x - 30.0f, frame.y() + 6.0f, 60.0f, 7.0f}, 3.5f);
        c.SetColor(kWhite.WithAlpha(0.18f));
        c.DrawLine({x - 28.0f, frame.y() + 14.0f}, {x + 28.0f, frame.y() + 14.0f}, 1.0f);
    }

    // The slider in the frame's foot: a rail, and the bar that runs in it with a grip at its right, drawn moved to the
    // right by `slide` of a pitch - open, the pucks fall through.
    const float rail_y = frame.bottom() - kFrameMargin + 6.0f;
    const RectF rail{frame.x() + 14.0f, rail_y, frame.width() - 28.0f, 10.0f};
    c.SetColor(kBlack.WithAlpha(0.45f));
    c.FillRoundedRect(rail, 5.0f);
    const float shift = std::clamp(slide, 0.0f, 1.0f) * kPitch * 0.5f;
    const RectF bar{rail.x() + 2.0f + shift, rail.y() + 1.5f, rail.width() - 30.0f, 7.0f};
    c.SetGradient(Linear({0.0f, bar.y()}, theme::kBoardLight, {0.0f, bar.bottom()}, theme::kStand));
    c.FillRoundedRect(bar, 3.5f);
    const RectF grip{bar.right() - 4.0f, rail.y() - 4.0f, 16.0f, 18.0f};
    c.SetGradient(Linear({grip.x(), 0.0f}, theme::kBoardLight, {grip.right(), 0.0f}, theme::kStand.Darker(0.2f)));
    c.FillRoundedRect(grip, 4.0f);
    c.SetColor(kBlack.WithAlpha(0.35f));
    c.DrawRoundedRect(grip, 4.0f, 1.0f);

    // The frame's edge: lit along the top, shaded along the foot.
    c.SetGradient(Linear({0.0f, frame.y()}, kWhite.WithAlpha(0.35f), {0.0f, frame.bottom()}, kBlack.WithAlpha(0.3f)));
    c.DrawRoundedRect(frame.Reduced(1.5f), 14.5f, 2.0f);
    c.SetColor(theme::kBoardDark.Darker(0.35f));
    c.DrawRoundedRect(frame, 16.0f, 1.2f);
}

void DrawStand(reckless::gfx::Canvas &c, const Layout &layout)
{
    const float frame_bottom = layout.FrameBottom();
    const float top          = kFrameTop - 14.0f;
    const float bottom       = frame_bottom + 36.0f;
    const float foot_top     = frame_bottom + 14.0f;
    const float foot_bottom  = frame_bottom + 50.0f;
    for (const float post_left : {kFrameLeft - 22.0f, kFrameLeft + layout.FrameWidth() - 4.0f})
    {
        // The post: rounded, lit across its middle.
        const RectF post{post_left, top, 26.0f, bottom - top};
        c.SetGradient(Linear({post.x(), 0.0f}, theme::kStand.Darker(0.2f), {post.right(), 0.0f},
                             theme::kStand.Darker(0.35f), {{0.35f, theme::kBoardMid}}));
        c.FillRoundedRect(post, 9.0f);
        c.SetColor(kWhite.WithAlpha(0.15f));
        c.DrawRoundedRect(post.Reduced(1.0f), 8.0f, 1.0f);
        // The clips that hold the frame, top and bottom.
        for (const float y : {kFrameTop + 26.0f, frame_bottom - 26.0f})
        {
            const PointF clip{post.CentreX(), y};
            c.SetGradient(Radial({clip.x - 2.0f, clip.y - 2.0f}, theme::kBoardLight, 8.0f, theme::kStand.Darker(0.2f)));
            c.FillEllipse(Circle(clip, 7.0f));
            c.SetColor(kBlack.WithAlpha(0.35f));
            c.DrawEllipse(Circle(clip, 7.0f), 1.0f);
        }
        // The foot: a wide wedge the post stands in.
        const float middle = post.CentreX();
        Path        foot;
        foot.MoveTo(middle - 30.0f, foot_top);
        foot.LineTo(middle + 30.0f, foot_top);
        foot.QuadTo(middle + 36.0f, foot_top, middle + 40.0f, foot_top + 6.0f);
        foot.LineTo(middle + 60.0f, foot_bottom - 6.0f);
        foot.QuadTo(middle + 62.0f, foot_bottom, middle + 55.0f, foot_bottom);
        foot.LineTo(middle - 55.0f, foot_bottom);
        foot.QuadTo(middle - 62.0f, foot_bottom, middle - 60.0f, foot_bottom - 6.0f);
        foot.LineTo(middle - 40.0f, foot_top + 6.0f);
        foot.QuadTo(middle - 36.0f, foot_top, middle - 30.0f, foot_top);
        foot.Close();
        c.SetGradient(Linear({0.0f, foot_top}, theme::kBoardMid, {0.0f, foot_bottom}, theme::kStand.Darker(0.3f)));
        c.FillPath(foot);
        c.SetColor(kWhite.WithAlpha(0.2f));
        c.DrawLine({middle - 29.0f, foot_top + 1.0f}, {middle + 29.0f, foot_top + 1.0f}, 1.0f);
    }
}

void DrawSlotRing(reckless::gfx::Canvas &c, PointF center, Color color, float thickness)
{
    c.SetColor(color);
    c.DrawEllipse(Circle(center, kHoleRadius - thickness / 2.0f), thickness);
}

void DrawKeyboardMarker(reckless::gfx::Canvas &c, const Layout &layout, int column)
{
    const float x = layout.ColumnX(static_cast<float>(column));
    const float y = kFrameTop - 3.0f;
    Path        chevron;
    chevron.MoveTo(x - 12.0f, y - 9.0f);
    chevron.LineTo(x, y + 1.0f);
    chevron.LineTo(x + 12.0f, y - 9.0f);
    c.SetColor(theme::kAmber);
    c.StrokePath(chevron, reckless::gfx::Stroke(4.0f, reckless::gfx::Stroke::Join::kCurved,
                                                reckless::gfx::Stroke::Cap::kRounded));
}

} // namespace knect4::app::art
