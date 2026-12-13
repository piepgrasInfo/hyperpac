#include "engine/math/hcHyperbolic.h"

#include <algorithm>
#include <cmath>

double hypMinkowski(const hcHypPoint &a, const hcHypPoint &b)
{
    return a.t * b.t - a.x * b.x - a.y * b.y;
}

double hypDistance(const hcHypPoint &a, const hcHypPoint &b)
{
    return std::acosh(std::max(1.0, hypMinkowski(a, b)));
}

hcHypPoint hypPolar(double angle, double distance)
{
    const double s = std::sinh(distance);
    return {s * std::cos(angle), s * std::sin(angle), std::cosh(distance)};
}

std::array<double, 2> hypToPoincare(const hcHypPoint &p)
{
    return {p.x / (1.0 + p.t), p.y / (1.0 + p.t)};
}

std::array<double, 2> hypProject(const hcHypPoint &p, double viewpoint)
{
    return {p.x / (viewpoint + p.t), p.y / (viewpoint + p.t)};
}

hcHypPoint hypFromPoincare(double u, double v)
{
    const double rr     = u * u + v * v;
    const double scale  = 1.0 / (1.0 - rr);
    return {2.0 * u * scale, 2.0 * v * scale, (1.0 + rr) * scale};
}

//------------------------------------------------------------------------------------------------------------
//                          hcHypIsometry
//------------------------------------------------------------------------------------------------------------

hcHypIsometry hcHypIsometry::rotation(double angle)
{
    const double c = std::cos(angle), s = std::sin(angle);
    hcHypIsometry r;
    r.m = {{{c, -s, 0.0}, {s, c, 0.0}, {0.0, 0.0, 1.0}}};
    return r;
}

hcHypIsometry hcHypIsometry::translation(double angle, double distance)
{
    // the boost along x, conjugated by the turn to the direction: R(a) B(d) R(-a), multiplied out
    const double c = std::cos(angle), s = std::sin(angle);
    const double ch = std::cosh(distance), sh = std::sinh(distance);
    hcHypIsometry b;
    b.m = {{{1.0 + (ch - 1.0) * c * c,	(ch - 1.0) * c * s,			sh * c},
            {(ch - 1.0) * c * s,		1.0 + (ch - 1.0) * s * s,	sh * s},
            {sh * c,					sh * s,						ch}}};
    return b;
}

hcHypIsometry hcHypIsometry::translationTo(const hcHypPoint &p)
{
    const double r = std::hypot(p.x, p.y);
    if(r == 0.0)
        return {};
    return translation(std::atan2(p.y, p.x), std::asinh(r));
}

hcHypIsometry hcHypIsometry::halfTurn()
{
    hcHypIsometry h;
    h.m = {{{-1.0, 0.0, 0.0}, {0.0, -1.0, 0.0}, {0.0, 0.0, 1.0}}};
    return h;
}

hcHypPoint hcHypIsometry::operator()(const hcHypPoint &p) const
{
    return {m[0][0] * p.x + m[0][1] * p.y + m[0][2] * p.t,
            m[1][0] * p.x + m[1][1] * p.y + m[1][2] * p.t,
            m[2][0] * p.x + m[2][1] * p.y + m[2][2] * p.t};
}

hcHypIsometry hcHypIsometry::operator*(const hcHypIsometry &other) const
{
    hcHypIsometry c;
    for(int i = 0; i < 3; ++i)
        for(int j = 0; j < 3; ++j)
            c.m[i][j] = m[i][0] * other.m[0][j] + m[i][1] * other.m[1][j] + m[i][2] * other.m[2][j];
    return c;
}

hcHypIsometry hcHypIsometry::inverse() const
{
    // J mᵀ J, J = diag(-1, -1, 1): the transpose, with the signs of the space-time entries turned
    hcHypIsometry inv;
    for(int i = 0; i < 3; ++i)
        for(int j = 0; j < 3; ++j)
        {
            const double sign = ((i == 2) == (j == 2)) ? 1.0 : -1.0;
            inv.m[i][j] = sign * m[j][i];
        }
    return inv;
}

hcHypPoint hcHypIsometry::origin() const
{
    return {m[0][2], m[1][2], m[2][2]};
}

//------------------------------------------------------------------------------------------------------------
//                          geodesics
//------------------------------------------------------------------------------------------------------------

double hypDirection(const hcHypIsometry &frame, const hcHypPoint &to)
{
    const hcHypPoint local = frame.inverse()(to);
    return std::atan2(local.y, local.x);
}

hcHypIsometry hypFrameTowards(const hcHypPoint &from, const hcHypPoint &to)
{
    const hcHypIsometry place = hcHypIsometry::translationTo(from);
    return place * hcHypIsometry::rotation(hypDirection(place, to));
}

hcHypPoint hypLerp(const hcHypPoint &a, const hcHypPoint &b, double s)
{
    const double d = hypDistance(a, b);
    if(d < 1e-12)
        return a;
    // on the hyperboloid the geodesic is the plane through a, b and the centre: sinh-weighted, as slerp on a sphere
    const double wa = std::sinh((1.0 - s) * d) / std::sinh(d);
    const double wb = std::sinh(s * d) / std::sinh(d);
    return {wa * a.x + wb * b.x, wa * a.y + wb * b.y, wa * a.t + wb * b.t};
}

//------------------------------------------------------------------------------------------------------------
//                          hcHypSegment
//------------------------------------------------------------------------------------------------------------

hcHypSegment::hcHypSegment(const hcHypPoint &a, const hcHypPoint &b) :
    length(hypDistance(a, b))
{
    frame   = length > 0.0 ? hypFrameTowards(a, b) : hcHypIsometry::translationTo(a);
    toFrame = frame.inverse();
}

double hcHypSegment::distance(const hcHypPoint &p, int *side) const
{
    // in the segment's frame the geodesic is y = 0: sinh of the distance to it is |y|, the foot (sinh s, 0, cosh s)
    // with tanh s = x / t
    const hcHypPoint q = toFrame(p);
    if(side != nullptr)
        *side = q.y > 0.0 ? 1 : (q.y < 0.0 ? -1 : 0);

    const double foot = std::atanh(std::clamp(q.x / q.t, -1.0 + 1e-15, 1.0 - 1e-15));
    if(foot <= 0.0)
        return std::acosh(std::max(1.0, q.t));
    if(foot >= length)
        return std::acosh(std::max(1.0, q.t * std::cosh(length) - q.x * std::sinh(length)));
    return std::asinh(std::fabs(q.y));
}

hcHypPoint hcHypSegment::offsetPoint(double s, double offset) const
{
    // along x to the foot, then up the perpendicular: B_x(sL) (0, sinh o, cosh o)
    const double l = s * length;
    const double so = std::sinh(offset), co = std::cosh(offset);
    const hcHypPoint local{std::sinh(l) * co, so, std::cosh(l) * co};
    return frame(local);
}
