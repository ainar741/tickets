# Feature Specification: Look refresh (dark glass, gradients, better fonts, role-aware admin)

**Feature Branch**: `rania018/look-refresh` (stacked on `rania018/kiosk`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: User description: "The vibes are not to my pleasing. Add tech vibes, add the possibility for gradients. The TV screen currently looks bad. The admin panel is worse, too minimal, especially the stats page. Use better fonts. Superadmin functionality that can't be done from admin or bank admin: don't show it to them as a feature they can't access, show them only what they can edit."

## Clarifications

### Session 2026-12-10

- Q: Which "tech" look? → A: **Dark glass.** A deep background lit by the bank's colour as a
  gradient glow, translucent glass cards with thin bright borders and soft shadows, and
  subtle animated accents. The bank's colours still drive it.
- Q: Which default font? → A: **IBM Plex Sans with IBM Plex Sans Arabic.** They ship with each
  app and are used whenever the bank has not uploaded fonts of its own.
- Q: Where may a bank use a gradient? → A: **Backgrounds plus key surfaces.** That means the
  kiosk and TV page backgrounds, the headers, the main buttons and the current-call card.
  Text stays checked for contrast.
- Q: How is the work organised? → A: As one new epic, 004, on its own branch, with one
  story per area.
- Q: Does the admin keep a neutral staff look? → A: **No.** The admin panel wears the
  bank's logo and brand identity (colours, fonts, gradient) in the same dark-glass style as
  the kiosk and the TV. This replaces the admin epic's earlier choice of a neutral staff
  look.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The bank can choose gradients and glass (Priority: P1)

The vendor (superadmin) sets the bank's look in the admin's Look page. Besides the existing
colours, the vendor can now choose a gradient style (none, linear or radial), its angle,
and end colours for the background and for the primary colour. The vendor can also turn
the translucent "glass" cards on or off, and choose the text colour used on the danger
colour. The admin previews show the result before saving.

**Why this priority**: The kiosk and TV redesigns read these settings. They have to exist,
with neutral defaults, before any screen can use them.

**Independent Test**: As the vendor, set a linear gradient from a dark green to a darker
green at 135° and save. Every screen that reads the bank's look receives the new values.
A screen that doesn't use them yet keeps working unchanged. With no gradient chosen, every
screen looks as it did before.

**Acceptance Scenarios**:

1. **Given** the default look, **When** the vendor opens the Look page, **Then** the
   gradient style is "none", the end colours equal their solid colours, and glass is on.
2. **Given** a linear gradient with two colours, **When** the vendor saves, **Then** the
   kiosk, the TV and the admin previews show that gradient within 5 seconds.
3. **Given** an end colour that leaves white text below the minimum contrast, **When** the
   vendor edits it, **Then** the Look page warns about it before saving, as it already
   does for the solid colours.
4. **Given** a bank admin (not the vendor), **When** they sign in, **Then** they can't
   change any of these settings (see User Story 4 for what they see).

---

### User Story 2 - The TV looks modern and stays readable with any palette (Priority: P1)

Customers in the hall read the TV from several metres away. Today the TV derives every
colour from the bank's primary and accent colours. With a light green palette it shows
green on green, and the "recent calls" heading can't be read. The new TV uses the bank's
whole look: background, surface and text colours, logo, background image, fonts and
gradient. It has a dark-glass layout:
- a glass header with the bank's logo, the branch name and a large clock;
- a current-call card with a gradient and a glow when a ticket is called;
- glass rows for the recent calls, where the live call is clearly marked;
- the waiting counts, each in its service's colour, with a person beside the count and a
  clock beside the estimated time;
- the ticker on glass.

**Why this priority**: The TV is the most visible screen in the branch, and it is the one
the user called "bad".

**Independent Test**: Show the TV with three palettes: the default, a light bank palette
(white background, green primary) and a dark gradient palette. In each one, the headings,
numbers, counter names and waiting counts can be read from across a room. Every text meets
the contrast minimum. Calling a ticket highlights it as before, and it is announced once.

**Acceptance Scenarios**:

1. **Given** any palette the vendor can choose, **When** the TV shows calls, **Then** every
   text meets the contrast minimum against what is directly behind it (FR-010).
2. **Given** the bank has a logo and fonts, **When** the TV starts, **Then** the header
   shows the logo, and the texts use the bank's fonts, with the Arabic font for Arabic.
3. **Given** no bank fonts, **When** the TV starts, **Then** it uses the default fonts
   that ship with it (IBM Plex Sans and IBM Plex Sans Arabic), even with no network.
4. **Given** a new call, **When** it arrives, **Then** the current-call card glows and
   pulses for the highlight time, and the matching row is marked.
5. **Given** each TV layout (ads left, ads right, ads on top, ads full screen, calls only),
   **When** it is shown, **Then** nothing overlaps or is cut off at 1920×1080 or 1280×720.

---

### User Story 3 - The kiosk gets the same glass look (Priority: P2)

The touchscreen kiosk takes on the same look. It shows the bank's gradient background,
glass service buttons with each service's colour as an accent edge, gradient primary
buttons (OK, categories, the selected language), and a glass header, result card, message
screen, closed screen and idle screen. Without bank fonts it uses the bundled defaults.

**Why this priority**: The kiosk already works and reads well; this story brings it in
line with the TV and the user's wish for a "tech" feel.

**Independent Test**: With the same three palettes, take a ticket in French and in
Arabic. Every screen (start, category, result, printer failure, message, closed, idle)
has the glass look, every text meets the contrast minimum, and the flow and timings are
unchanged.

**Acceptance Scenarios**:

1. **Given** glass is on, **When** the start screen shows, **Then** the service buttons
   are translucent cards with the service colour as an edge or glow, over the bank's
   background.
2. **Given** glass is off, **When** any screen shows, **Then** the cards are solid surfaces,
   as they are today.
3. **Given** Arabic, **When** any screen shows, **Then** it is mirrored and uses the Arabic
   font.

---

### User Story 4 - Staff see only what they can edit (Priority: P1)

A bank admin or branch manager signs in to the admin. Today they see the Look page and
the brand and theme settings, all locked with a "superadmin only" mark, as well as other
locked rows. They can do nothing with these, so the dashboard feels cluttered and
confusing. After this change, each role sees only the features it can use.

**Why this priority**: It is a direct user request. It is small and independent of the
visual work, and it removes confusion for every daily user of the admin.

**Independent Test**: Sign in as a bank admin. The menu has no Look page, the settings
list has no brand or theme group, and no setting row anywhere is shown locked (in
Settings, Ticket or the per-screen overrides). Sign in as the vendor: everything is there.
Sign in as a viewer: the pages they may open still show real data read-only, as before.

**Acceptance Scenarios**:

1. **Given** a bank admin, **When** they look at the menu, **Then** there is no Look entry.
   **When** they open its address directly, **Then** they get the existing "not allowed"
   page.
2. **Given** a bank admin, **When** they open Settings, **Then** groups in which they can
   edit nothing are not listed, and rows they can't edit are not shown in the other
   groups.
3. **Given** a bank admin on the Ticket page, **When** it shows, **Then** the
   vendor-only ticket logo row is not shown, and the preview still shows the logo the
   vendor set.
4. **Given** a viewer or branch manager, **When** they open a settings page they may read,
   **Then** they see the values read-only with the existing banner. Settings above even
   the bank admin's role are not shown to them either.
5. **Given** the vendor, **When** they sign in, **Then** nothing is hidden.

---

### User Story 5 - The admin looks modern and its statistics tell a story (Priority: P2)

Staff use the admin every day. It wears the bank's identity, the same way the kiosk and the
TV do:
- the bank's logo and name in the header;
- the bank's colours and gradient on the background, the menu, the buttons and the charts;
- the bank's fonts, or the bundled defaults;
- the dark-glass style: a sidebar with icons, glass cards with depth.

A look change made by the vendor shows in the admin too, without reloading. The sign-in
page uses the last look this browser saw, or the neutral defaults the first time.

The statistics page becomes a dashboard:
- headline figures with an icon and their change against the previous period of the same
  length;
- an area chart of tickets issued and served, with a value shown on hover;
- a waiting-time chart;
- each service's share of tickets;
- export as a toolbar button.

Waiting and service times show as durations (for example "4 min 12 s"), not as raw
seconds as they do today.

**Why this priority**: It is a visible improvement that the user asked for, but it
doesn't block the other stories.

**Independent Test**: As a branch manager, open Statistics for "last 7 days" on the demo
data:
- each headline figure shows its value and the change against the 7 days before;
- hovering over the chart shows the day's values;
- times read as minutes and seconds;
- export still produces the same file.

The whole admin works with no internet access, and the first page loads as fast as
before (within the existing size budget).

**Acceptance Scenarios**:

1. **Given** a period, **When** the statistics load, **Then** each headline figure shows
   its value, an arrow, and the percentage change against the previous period. When the
   previous period has no data, it shows "—" instead of a percentage.
2. **Given** wait and service times, **When** they show anywhere on the page (cards,
   chart axis, bars, table), **Then** they are formatted as durations.
3. **Given** Arabic, **When** the admin shows, **Then** the layout is mirrored and the
   Arabic font is used.
4. **Given** the Look page, **When** the vendor changes the gradient or glass settings,
   **Then** the kiosk and TV previews follow the new look before saving.
5. **Given** the bank's look (for example BNA's green and grey with its logo), **When** a
   bank admin signs in, **Then** the header shows the bank's logo and name, and the menu,
   buttons, cards and charts use the bank's colours.
6. **Given** a light bank palette, **When** the admin shows, **Then** tables, forms and
   small texts still meet the contrast minimum.

---

### User Story 6 - The installed machine has everything for the new look (Priority: P3)

A technician installs a branch machine from the offline installer. The kiosk and TV show
the new look, with the bundled fonts and the visual effects, and need no internet. A dark
demo palette for BNA is available as data on the development server for demonstrations
and screenshots.

**Why this priority**: The other stories can be checked on a workstation. This one makes
sure the installed machine matches.

**Independent Test**: Build the apps as the installer does, then run them on a clean system
that has only the installer's runtime packages. Both screens start with the new look, the
default fonts and the effects, and log no missing modules.

**Acceptance Scenarios**:

1. **Given** the installer's package list, **When** the kiosk and TV start, **Then** no
   visual module is missing.
2. **Given** the font files, **When** the source is reviewed, **Then** their licence
   files sit next to them.

### Edge Cases

- **Light palettes** (white background, light surfaces): glass cards must stay visible,
  using a slightly darker translucent tint and a visible border. Text uses the bank's text
  colours, not white on light.
- **A gradient with two near-identical colours** looks like a solid background. That is
  allowed.
- **A gradient whose end colour breaks text contrast**: the Look page warns. The screens
  still show it, because the bank chose it.
- **A bank background image with a gradient**: the image wins, and the gradient shows only
  while the image loads or if it fails.
- **Bank fonts that fail to load**: the bundled defaults are used, never a monospace or
  missing-glyph font.
- **Low-power hardware**: the effects (glow, shadows, blur) must not make the TV or the
  kiosk stutter. Animation is limited to the call highlight, the ticker and small accents.
- **A role with no editable setting in a group**: the group is hidden. If that leaves a
  menu page with nothing to show, the page is hidden from the menu as well.
- **Statistics where the previous period has no data**: the change shows "—", never
  "+∞%".

## Requirements *(mandatory)*

### Functional Requirements

**Look settings (US1)**

- **FR-001**: The bank's look MUST offer, besides the existing colours:
  - a gradient style (none, linear or radial; default none);
  - a gradient angle (0-359°; default 135°);
  - an end colour for the background and one for the primary colour (each defaulting to
    its solid colour);
  - glass cards on or off (default on);
  - a text colour for text on the danger colour.
- **FR-002**: Only the vendor (superadmin) MAY change these settings. They apply to the
  whole bank, and a branch override is possible, as with the other colours.
- **FR-003**: With the defaults, every screen MUST look as it does today apart from the
  glass styling and the fonts. No gradient appears unless the vendor chooses one.
- **FR-004**: The Look page MUST warn when an end colour breaks the contrast with the text
  shown on it, as it already does for the solid colours.

**Shared look rules (US2, US3, US5)**

- **FR-010**: Every text on the kiosk and the TV MUST reach a contrast of at least 4.5:1
  with what is directly behind it, or 3:1 for large text (headings, ticket numbers). The
  bank's text colours are used to achieve this, never text derived from the accent or
  primary colour.
- **FR-011**: Without bank fonts, the kiosk, the TV and the admin MUST use the bundled IBM
  Plex Sans (Latin) and IBM Plex Sans Arabic (Arabic). They work with no network. With
  bank fonts, those win.
- **FR-012**: No screen MAY contain a bank-specific colour, font, logo or text in its code.
  The defaults stay neutral.
- **FR-013**: Glass MUST stay visible on light and on dark backgrounds.

**TV (US2)**

- **FR-020**: The TV MUST use all of the bank's look: background, surface, text and
  text-on colours, gradient, glass, logo, background image and fonts. The two old TV
  colour settings remain a fallback.
- **FR-021**: The TV MUST keep all its current behaviour: calls, the highlight and its
  timing, announcements, ads, the layouts, the ticker, the clock, offline, identify and
  remote commands.
- **FR-022**: Every TV layout MUST fit at 1920×1080 and 1280×720 without overlap or
  clipping.

**Kiosk (US3)**

- **FR-030**: Every kiosk screen MUST use the glass look and the gradient settings. The
  flow, timings and texts are unchanged.

**Admin roles (US4)**

- **FR-040**: The admin MUST NOT show a user any setting, settings group, page or control
  that their role can't use. A locked or "superadmin only" mark MUST NOT appear for any
  role.
- **FR-041**: Read-only roles keep their read-only view of pages they may open, limited
  to settings a bank admin could edit.
- **FR-042**: Opening a hidden page by its address MUST still show the existing "not
  allowed" page.

**Admin look and statistics (US5)**

- **FR-050**: The admin MUST use the bank's look: logo and name in the header, the bank's
  colours, gradient and glass setting, and the bank's fonts (or the bundled defaults), in
  the dark-glass style with icons in the menu. It follows the same contrast rules as the
  kiosk and the TV (FR-010), applied to the admin's text sizes.
- **FR-050a**: A look change MUST show in an open admin within 5 seconds. The sign-in page
  MUST use the last look seen in that browser, or the neutral defaults.
- **FR-051**: The statistics page MUST show:
  - headline figures with their change against the previous period of the same length;
  - an issued/served chart that shows the values on hover;
  - a waiting-time chart;
  - each service's share;
  - export from a toolbar.
- **FR-052**: Waiting and service times MUST show as durations everywhere on the
  statistics page.
- **FR-053**: The admin MUST keep working with no internet access, and its first page MUST
  stay within the existing size budget.
- **FR-055**: The admin MUST show each thing in one place. The menu is grouped: monitoring
  (live, statistics, audit log), what customers see and hear, and configuration. Everything
  about the TVs is under one entry, and everything about the kiosk under another. A page that
  is a tab of another is listed only for roles that can't open that other page. The settings
  list is in sections and leaves out the groups the role edits on their own page.
- **FR-056**: The Look page MUST offer ready-made palettes as starting points. Choosing one
  fills in the colours, gradient and glass setting of the form without saving; the previews
  follow, and every value can still be changed. Each palette MUST pass the contrast rules
  (FR-010) and belong to no bank (FR-012).
- **FR-054**: The admin's kiosk and TV previews MUST follow the new look and the gradient
  and glass settings.

**Installation (US6)**

- **FR-060**: The installer MUST provide everything the new look needs (fonts and visual
  effects) with no network.
- **FR-061**: The font licences MUST ship with the fonts.

### Key Entities

- **Bank look**: the existing colours, name, logos, background and fonts, plus gradient
  style, gradient angle, background end colour, primary end colour, glass on/off, and
  text on danger. It is set by the vendor, and a branch may override it.
- **Role**: viewer, agent, branch manager, bank admin, vendor (superadmin). A role decides
  what is shown, not just what is editable.
- **Statistics period**: the chosen range, plus the previous range of the same length used
  for comparison.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With each of three reference palettes (the default, a light bank palette and
  a dark gradient palette), every text on every TV and kiosk screen reaches the contrast
  minimum (4.5:1, or 3:1 for large text). This is checked on screenshots.
- **SC-002**: A bank admin sees zero locked or "superadmin only" items anywhere in the
  admin.
- **SC-003**: A look change saved by the vendor shows on the kiosk, the TV and open admin
  pages within 5 seconds.
- **SC-004**: The statistics page shows the period-over-period change for every headline
  figure, and no time on it is shown as raw seconds.
- **SC-005**: The admin's first page stays within its size budget, and every app works with
  the network cable unplugged.
- **SC-006**: The TV keeps a smooth display on the target hardware. The call highlight
  animation and the ticker show no visible stutter.
- **SC-007**: In a side-by-side review, the user judges the TV, the kiosk and the admin
  statistics page to have the "tech" feel they asked for.

## Assumptions

- The new look settings use kinds of values the server already accepts (colour, choice,
  number, on/off). The server needs no code change, only its copy of the settings list
  refreshed. jiro still has to agree to the contract change.
- The admin uses the bank-level (global) look, not a branch's override, so switching
  branches in the admin doesn't change its colours. This replaces the admin epic's choice of
  a neutral staff look (002 research R18).
- IBM Plex Sans and IBM Plex Sans Arabic are under the SIL Open Font License, which allows
  bundling them with the apps.
- The previous-period comparison uses the existing statistics data for the range just
  before. No new server data is needed.
- The TV and the kiosk keep their current screens, flows and texts. Only the look changes.
- The BNA palette on the development server is demo data, not part of the product.
