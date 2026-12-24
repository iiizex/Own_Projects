# Generates the default map (4-fold mirror symmetric) as ASCII.  # wall  o pillar  + boost pad  S spawn
ROWS, COLS = 32, 48
g = [['.'] * COLS for _ in range(ROWS)]
spawn_order = []
def put(r, c, ch):
    for rr, cc in {(r, c), (r, COLS-1-c), (ROWS-1-r, c), (ROWS-1-r, COLS-1-c)}:
        g[rr][cc] = ch
def hline(r, c0, c1, ch='#'):
    for c in range(c0, c1+1): put(r, c, ch)
def vline(c, r0, r1, ch='#'):
    for r in range(r0, r1+1): put(r, c, ch)

# centre citadel (gates in the middle of each side)
hline(11, 18, 22); vline(18, 11, 14)
for (r, c) in [(13, 21)]: put(r, c, 'o')
for (r, c) in [(15, 23)]: put(r, c, '+')
# corner bunkers (L shapes) + pillars in front of them
hline(5, 3, 8); vline(3, 5, 10)
put(8, 6, 'o'); put(10, 6, 'o'); put(8, 8, 'o')
# T-shaped lane divider north of the citadel
hline(8, 12, 19); vline(15, 2, 7)
# approach corridors on the sides
vline(8, 9, 12)
put(14, 5, 'o')
# boost pads on the long lanes
put(3, 20, '+'); put(14, 3, '+'); put(6, 11, '+')
# spawns
for (r, c) in [(13, 2), (2, 10)]: put(r, c, 'S')
lines = [''.join(row) for row in g]
if __name__ == '__main__':
    import sys
    open(sys.argv[1], 'w').write('\n'.join(lines) + '\n')
    print('\n'.join(lines))
