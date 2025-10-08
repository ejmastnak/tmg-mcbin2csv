"""
Used when reverse engineering scale factors to see if any
turned out to be obviously rational numbers. E.g. in the
spirit of how 2666.67 is in all likelihood 8000/3.
"""

def closest_rational(x, N, D):
    best_p, best_q = 0, 1
    min_diff = abs(x - best_p / best_q)
    
    for q in range(1, D + 1):
        # Ideal numerator for this denominator
        p = round(x * q)
        # Clamp numerator to allowed range
        p = max(0, min(N, p))
        diff = abs(x - p / q)
        if diff < min_diff:
            min_diff = diff
            best_p, best_q = p, q

    return best_p, best_q

if __name__ == "__main__":
    x = 1241.212
    N = 10000
    D = 10000
    p, q = closest_rational(x, N, D)
    print(f"Closest rational to {x} with numerator ≤ {N} and denominator ≤ {D}: {p}/{q}")
    print(f"Decimal approximation: {p/q}")
