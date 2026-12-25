/// @brief Rasterize the solid quadratic outlines used in the verified Knight English DefineFont3 table.
internal sealed class KnightHudGlyph {
    /// @brief Oversampling factor used to integrate coverage at fractional pixel positions.
    const int Samples = 8;
    /// @brief Serialized outline, with no styles beyond solid fills.
    readonly byte[] Shape;
    /// @brief Current bit position while decoding one glyph, MSB first.
    int Bit;
    /// @brief Horizontal position in the font's 20480 unit grid.
    int X;
    /// @brief Vertical position in the font's 20480 unit grid.
    int Y;
    /// @brief Per-subscanline crossings in font units. Pairs enclose filled spans.
    readonly List<int>[] Crossings = Enumerable.Range(0, 20 * Samples).Select(_ => new List<int>()).ToArray();
    /// @brief Unscaled advance of this code point.
    internal int Advance { get; }

    /// @brief Decode one verified glyph at the native 720p HUD scale.
    internal KnightHudGlyph(byte[] shape, int advance) {
        Shape = shape;
        Advance = advance;
        int fill = Read(4);
        if (Read(4) != 0) { throw new InvalidDataException("Stroked font unsupported"); }
        while (true) {
            if (Read(1) == 0) {
                int flags = Read(5);
                if (flags == 0) { break; }
                if ((flags & 24) != 0) { throw new InvalidDataException("Unexpected font style"); }
                if ((flags & 1) != 0) {
                    int n = Read(5);
                    X = Signed(n);
                    Y = Signed(n);
                }
                if ((flags & 2) != 0) { Read(fill); }
                if ((flags & 4) != 0) { Read(fill); }
                continue;
            }
            bool straight = Read(1) != 0;
            int bits = Read(4) + 2;
            if (!straight) {
                int sx = X, sy = Y;
                int cx = sx + Signed(bits), cy = sy + Signed(bits);
                int tx = cx + Signed(bits), ty = cy + Signed(bits);
                for (int step = 1; step <= 8; ++step) {
                    int a = 8 - step;
                    Edge((sx * a * a + 2 * cx * a * step + tx * step * step) / 64,
                         (sy * a * a + 2 * cy * a * step + ty * step * step) / 64);
                }
            } else if (Read(1) != 0) {
                Edge(X + Signed(bits), Y + Signed(bits));
            } else if (Read(1) != 0) {
                Edge(X, Y + Signed(bits));
            } else {
                Edge(X + Signed(bits), Y);
            }
        }
        foreach (List<int> row in Crossings) {
            if (row.Count % 2 != 0) { throw new InvalidDataException("Open glyph contour"); }
            row.Sort();
        }
    }

    /// @brief Decode a bounded unsigned bit field.
    int Read(int size) {
        if (Bit + size > Shape.Length * 8) { throw new InvalidDataException("Incomplete outline"); }
        int value = 0;
        for (int i = 0; i < size; ++i) {
            value = (value << 1) | ((Shape[Bit / 8] >> (7 - Bit % 8)) & 1);
            ++Bit;
        }
        return value;
    }

    /// @brief Sign extend a relative move from the compact shape stream.
    int Signed(int size) => Read(size) << (32 - size) >> (32 - size);

    /// @brief Intersect each edge with half-open scanlines, avoiding double counting shared vertices.
    void Edge(int endX, int endY) {
        for (int i = 0; i < Crossings.Length; ++i) {
            double y = ((i + 0.5) / Samples - 15) / KnightHudFont.Scale;
            if (y < Math.Min(Y, endY) || y >= Math.Max(Y, endY)) { continue; }
            Crossings[i].Add((int)Math.Round(X + (endX - X) * (y - Y) / (endY - Y)));
        }
        X = endX;
        Y = endY;
    }

    /// @brief Add fill coverage to the private single-line signature at its layout position.
    internal void Draw(byte[] buffer, int width, double origin) {
        for (int i = 0; i < Crossings.Length; ++i) {
            List<int> row = Crossings[i];
            for (int j = 0; j < row.Count; j += 2) {
                int left = (int)Math.Round((origin + row[j] * KnightHudFont.Scale) * Samples);
                int right = (int)Math.Round((origin + row[j+1] * KnightHudFont.Scale) * Samples);
                for (int x = Math.Max(0, left); x < Math.Min(width * Samples, right); ++x) {
                    ++buffer[(i / Samples) * width + x / Samples];
                }
            }
        }
    }
}
