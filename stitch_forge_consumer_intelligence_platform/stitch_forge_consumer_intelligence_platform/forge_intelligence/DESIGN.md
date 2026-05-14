---
name: Forge Intelligence
colors:
  surface: '#1d100c'
  surface-dim: '#1d100c'
  surface-bright: '#463630'
  surface-container-lowest: '#170b07'
  surface-container-low: '#261813'
  surface-container: '#2a1c17'
  surface-container-high: '#352721'
  surface-container-highest: '#41312c'
  on-surface: '#f7ddd4'
  on-surface-variant: '#e2bfb3'
  inverse-surface: '#f7ddd4'
  inverse-on-surface: '#3c2d27'
  outline: '#a98a7f'
  outline-variant: '#594138'
  surface-tint: '#ffb59a'
  primary: '#ffb59a'
  on-primary: '#5b1b00'
  primary-container: '#ff6b2b'
  on-primary-container: '#5c1c00'
  inverse-primary: '#a83900'
  secondary: '#4fdbc8'
  on-secondary: '#003731'
  secondary-container: '#04b4a2'
  on-secondary-container: '#003f38'
  tertiary: '#71d2ff'
  on-tertiary: '#003547'
  tertiary-container: '#00a5d7'
  on-tertiary-container: '#003648'
  error: '#ffb4ab'
  on-error: '#690005'
  error-container: '#93000a'
  on-error-container: '#ffdad6'
  primary-fixed: '#ffdbce'
  primary-fixed-dim: '#ffb59a'
  on-primary-fixed: '#380d00'
  on-primary-fixed-variant: '#802a00'
  secondary-fixed: '#71f8e4'
  secondary-fixed-dim: '#4fdbc8'
  on-secondary-fixed: '#00201c'
  on-secondary-fixed-variant: '#005048'
  tertiary-fixed: '#c0e8ff'
  tertiary-fixed-dim: '#71d2ff'
  on-tertiary-fixed: '#001e2b'
  on-tertiary-fixed-variant: '#004d66'
  background: '#1d100c'
  on-background: '#f7ddd4'
  surface-variant: '#41312c'
typography:
  display-lg:
    fontFamily: Inter
    fontSize: 24px
    fontWeight: '600'
    lineHeight: 32px
    letterSpacing: -0.02em
  display-sm:
    fontFamily: Inter
    fontSize: 18px
    fontWeight: '600'
    lineHeight: 24px
    letterSpacing: -0.01em
  body-md:
    fontFamily: Inter
    fontSize: 14px
    fontWeight: '400'
    lineHeight: 20px
    letterSpacing: 0em
  body-sm:
    fontFamily: Inter
    fontSize: 12px
    fontWeight: '400'
    lineHeight: 16px
    letterSpacing: 0em
  label-caps:
    fontFamily: Inter
    fontSize: 11px
    fontWeight: '600'
    lineHeight: 12px
    letterSpacing: 0.12em
  data-lg:
    fontFamily: JetBrains Mono
    fontSize: 16px
    fontWeight: '500'
    lineHeight: 20px
    letterSpacing: -0.02em
  data-md:
    fontFamily: JetBrains Mono
    fontSize: 13px
    fontWeight: '500'
    lineHeight: 18px
    letterSpacing: -0.01em
  data-sm:
    fontFamily: JetBrains Mono
    fontSize: 11px
    fontWeight: '400'
    lineHeight: 14px
    letterSpacing: 0em
rounded:
  sm: 0.125rem
  DEFAULT: 0.25rem
  md: 0.375rem
  lg: 0.5rem
  xl: 0.75rem
  full: 9999px
spacing:
  xs: 4px
  sm: 8px
  md: 16px
  lg: 24px
  xl: 32px
  gutter: 16px
---

## Brand & Style

This design system is built for high-velocity decision-making, merging the information density of a financial terminal with the refined minimalism of a modern developer platform. It evokes an atmosphere of surgical precision, technical authority, and industrial strength.

The aesthetic follows a **High-Contrast Minimalist** direction with subtle **Brutalist** influences. It rejects decorative fluff in favor of structural clarity. Visual hierarchy is established through rigid grid alignment and sharp color contrast rather than depth or ornamentation. The emotional response is one of total control and clarity amidst complex data streams.

## Colors

The palette is strictly functional. The primary background is a deep, near-black neutral that minimizes eye strain during long sessions. The accent color, **Deep Saffron**, is reserved for primary actions, critical focus states, and brand signatures. 

Surface colors use incremental tonal shifts to denote nesting and priority. Status colors are saturated and high-contrast, ensuring that alerts and trends are immediately visible against the dark canvas. Grayscale values are tuned to provide clear separation between structural labels and active content.

## Typography

This design system utilizes a dual-font strategy to separate UI navigation from raw data consumption. 

- **Inter** handles all interface labels, body copy, and headlines. It provides a neutral, highly readable foundation.
- **JetBrains Mono** is mandatory for all numeric data, code snippets, timestamps, and terminal-style readouts. The tabular figures of the monospace font ensure that columns of data remain perfectly aligned for easy scanning.

**Label-caps** is the primary stylistic signature for section headers and metadata, utilizing wide tracking to create a rhythmic "ledger" feel.

## Layout & Spacing

The layout is built on a rigid **4px grid system**. All margins, padding, and component heights must be multiples of 4 to maintain mathematical consistency.

- **Sidebar:** A fixed 220px left rail for primary navigation.
- **Top Bar:** A fixed 48px header containing the live scrolling data ticker.
- **Density:** High density is preferred. Components should utilize tight padding (8px or 12px) to maximize the amount of information visible on a single screen.
- **Grid:** Use a 12-column fluid grid for the main content area, with 16px gutters. Widgets and cards should snap to this grid.

## Elevation & Depth

This system avoids drop shadows and blurs entirely. Depth is communicated strictly through **Tonal Layering** and **Structural Borders**.

- **Level 0 (Base):** #0D0D0F (The canvas).
- **Level 1 (Surface):** #141416 with a 1px #2A2A2F border. Used for primary cards and content modules.
- **Level 2 (Elevated):** #1C1C1F with a 1px #2A2A2F border. Used for hover states, dropdown menus, and modals.

When elements overlap, the border contrast provides the necessary separation. This creates a flat, architectural feel reminiscent of professional technical instruments.

## Shapes

The shape language is disciplined and geometric. 

- **Cards/Modules:** Use a consistent **8px border-radius** to soften the high-density grid without losing the technical edge.
- **Interactive Elements:** Buttons, inputs, and tags use a smaller **4px radius** to feel more like tactile controls.
- **Indicators:** Small status dots or icons remain sharp or use minimal rounding to maintain the "pixel-perfect" aesthetic.

The combination of sharp 1px borders and slight rounding provides a premium "hardware" feel, like a machined piece of equipment.

## Components

### Buttons
- **Primary:** Background #FF6B2B, Text #0D0D0F (Black), 4px radius.
- **Secondary/Ghost:** Background transparent, 1px border #2A2A2F, Text #F2F2F2.
- **Hover:** 150ms ease-out. Primary darkens slightly; Secondary border changes to #FF6B2B.

### Data Grids
- Headers use **label-caps** typography with #888896 muted text.
- Row lines are 1px solid #2A2A2F.
- Numerical cells must use **JetBrains Mono**.
- Hover state on rows: background #1C1C1F.

### Cards
- Background #141416, 1px border #2A2A2F, 8px radius.
- No shadows.
- Internal padding: 16px for standard, 12px for high-density.

### Inputs
- Background #0D0D0F, 1px border #2A2A2F, 4px radius.
- Focus state: Border color #FF6B2B.

### Live Ticker
- Height 48px, background #141416.
- Text scrolls horizontally.
- Values use **JetBrains Mono**. Green (#22C55E) for up, Red (#EF4444) for down.

### Sidebar Navigation
- Width 220px.
- Active state: Left 2px border #FF6B2B, Text #F2F2F2.
- Inactive state: Text #888896.