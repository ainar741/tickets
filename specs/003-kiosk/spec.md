# Feature Specification: Kiosk ("Take a ticket")

**Feature Branch**: `rania018/kiosk` (stacked on `jiro-claude`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: User description: "jiro asked to create the UI for the kiosk. The UI is a new Qt Quick screen inside jiro's app (apps/ticket-reservation), not a separate app: it replaces only his kiosk_window and reuses his api_client, texts and ticket_printer, which are already tested. What his kiosk still lacks is what this epic is about: the bank's layout choice (grid, list or large buttons), colours, fonts, logo, background, the idle screen, and keeping the last known state across restarts. The two bugs reported to jiro are in scope too, in case he has not fixed them first. Contract-first, offline-tolerant, client-agnostic, ar/fr/en with Arabic right to left."

## Clarifications

### Session 2026-12-10

Jiro's kiosk landed on `jiro-claude` (d691b93) while this spec was being written: a Qt
Widgets screen in `apps/ticket-reservation` on the Go API, with tested `api_client`,
`texts` and `ticket_printer` code, ESC/POS printing, priority categories and Arabic. It
does not follow `kiosk.template`, theme, fonts, logo, background or idle mode, and keeps
no state across restarts. This epic is therefore the kiosk **UI**: it builds on that code
rather than beside it.

- Q: Service names in several languages? → A: Yes, the contract's `{fr, en, ar}` name. The
  Go API now serves it (no mismatch entry needed).
- Q: Priority categories? → A: Yes. When priority handling is on (`priority.mode` is not
  `none`) and the bank has priority categories, a category choice follows the service, its
  first choice a normal ticket. Otherwise the tap on the service prints the ticket.
- Q: How long does the ticket screen stay up? → A: 8 seconds, with an "OK" button to close
  it early. The ticket is printed now, so the screen is a confirmation. When printing fails,
  the screen says so, asks the customer to note the number, and stays 20 seconds.
- Q: New app or jiro's? → A: Jiro's app. The Widgets screen is replaced by a Qt Quick UI in
  the same app, reusing `api_client`, `texts` and `ticket_printer`; no second kiosk binary.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A customer takes a ticket for a service (Priority: P1)

A customer walks into the branch, taps "Cash withdrawal" on the touchscreen and sees their
ticket number, for example "A045", in large type, with how many people are ahead and,
if the bank enables it, the estimated wait. After a short time the screen goes back to the
start, ready for the next customer.

**Why this priority**: This is the reason the kiosk exists. Without it, nobody gets into the
queue. On its own it is a usable product: one language, the default look, no idle screen.

**Independent Test**: Start the branch server with two active services, start the kiosk, tap
a service and check that the number shown is the one the server issued, that the ticket
appears in the queue (on the TV and in the admin), and that the kiosk is back at the start
after the timeout.

**Acceptance Scenarios**:

1. **Given** the branch is open and has active services, **When** the kiosk starts, **Then**
   it shows one button per active service, in the order the admin set.
2. **Given** the services screen, **When** the customer taps a service, **Then** within
   2 seconds the kiosk shows the issued ticket number and the service name.
3. **Given** waiting-count display is on, **When** the ticket is shown, **Then** it shows the
   number of people ahead; **Given** estimated-wait display is on, **Then** it also shows the
   estimated wait in minutes. When either is off, that line is not shown.
4. **Given** the ticket was printed, **When** 8 seconds pass or the customer taps "OK",
   **Then** the kiosk returns to the start screen.
5. **Given** printing failed, **When** the ticket screen shows, **Then** it says the ticket
   could not be printed and asks the customer to note the number, and it returns to the start
   after 20 seconds or when the customer taps "OK".
6. **Given** a service button shows a waiting count, **When** another customer takes a ticket
   or an agent calls one, **Then** the count on the button updates without anyone touching
   the kiosk.
7. **Given** a customer taps a service twice quickly, **When** the requests are handled,
   **Then** only one ticket is issued.

---

### User Story 2 - The customer uses the kiosk in their language (Priority: P2)

An Arabic-speaking customer taps "العربية"; all texts on the kiosk switch to Arabic, laid out
right to left, in the bank's Arabic font. The next customer finds the kiosk back in the
default language.

**Why this priority**: The branch serves Arabic and French speakers (and English where the
bank wants). It depends on Story 1 only for what is shown.

**Independent Test**: Set the kiosk languages to ar, fr and en with French as default, then
check each screen in each language: the texts come from the bank's text catalog, and Arabic
mirrors the layout.

**Acceptance Scenarios**:

1. **Given** the kiosk offers more than one language, **When** the start screen shows,
   **Then** it shows one choice per offered language, in the bank's order; **Given** it offers
   one language, **Then** no language choice is shown.
2. **Given** the customer picks a language, **When** any screen shows, **Then** every text,
   including service names, is in that language, taken from the bank's texts and settings.
3. **Given** Arabic is picked, **When** any screen shows, **Then** the layout is mirrored
   right to left and the bank's Arabic font is used; Latin text uses the bank's Latin font.
4. **Given** a customer changed the language, **When** the kiosk returns to the start after
   their ticket or after the idle timeout, **Then** the default language is back.
5. **Given** a text is missing in the chosen language, **When** it is shown, **Then** the
   kiosk shows it in the default language instead of an empty space or a key name.

---

### User Story 3 - The kiosk wears the bank's brand and layout (Priority: P3)

The bank's admin sets the colours, logo, background, fonts, welcome text and the "large
buttons" layout in the admin dashboard. Within seconds the kiosk looks like the admin
preview, with no change to the kiosk's software.

**Why this priority**: One build serves every bank. It makes the kiosk sellable but is not
needed to issue tickets.

**Independent Test**: Change the template, theme colours, logo and welcome text in the admin;
check that the kiosk follows each change live and matches the admin preview for the grid,
list and large-buttons templates.

**Acceptance Scenarios**:

1. **Given** the kiosk template is grid, list or large buttons, **When** the services screen
   shows, **Then** the services are laid out in that template.
2. **Given** the bank set theme colours, a brand name, logo, background, fonts and a welcome
   text, **When** the kiosk shows, **Then** it uses them; where a value is not set it uses the
   product defaults.
3. **Given** a service has its own colour and icon, **When** its button shows, **Then** the
   button uses them.
4. **Given** the admin changes a branding value, **When** the change is saved, **Then** the
   kiosk shows it within 5 seconds without a restart.
5. **Given** an image (logo, background, icon) is downloaded, **When** its content does not
   match the expected checksum, **Then** the kiosk does not show it and keeps the previous
   one or the default.

---

### User Story 4 - The kiosk keeps going when the network is shaky (Priority: P4)

The network cable is pulled. The kiosk keeps showing the last services and the bank's
branding, shows a small offline marker, and tells a customer who taps a service that no
ticket can be issued right now. When the network comes back, it catches up by itself.

**Why this priority**: The branch must not see a blank or broken screen. It builds on
Stories 1–3.

**Independent Test**: Stop the server while the kiosk runs, then restart the kiosk while the
server is still down, then start the server again; check the screen at each step and that no
ticket was issued while offline.

**Acceptance Scenarios**:

1. **Given** the kiosk is connected, **When** the server becomes unreachable, **Then** the
   offline marker appears within 45 seconds and the last screen stays as it was.
2. **Given** the kiosk is offline, **When** a customer taps a service, **Then** the kiosk
   shows the offline message and issues no ticket, then returns to the start.
3. **Given** the kiosk restarts while the server is down, **When** it starts, **Then** it
   shows the last known services and branding with the offline marker.
4. **Given** the kiosk is offline, **When** the server is back, **Then** within 30 seconds the
   marker disappears and the kiosk shows the current services, counts and branding.
5. **Given** the kiosk's own clock is wrong, **When** it shows a time (closed screen, opening
   time), **Then** the time follows the server's clock.

---

### User Story 5 - Customers understand when no ticket can be issued, and the kiosk rests when idle (Priority: P5)

After hours, the kiosk says the branch is closed and when it opens. When a service's daily
ticket limit is reached or a service was just disabled, the customer sees why, in their
language. When nobody touches the kiosk for a while, it shows the bank's welcome screen.

**Why this priority**: These cases happen every day but are less frequent than taking a
ticket.

**Independent Test**: Set the opening hours so the branch is closed, set a daily limit of
one ticket, disable a service between page load and tap, and leave the kiosk untouched; check
the message for each case and the idle screen in each idle mode.

**Acceptance Scenarios**:

1. **Given** the branch is closed, **When** the kiosk shows, **Then** it shows the closed
   message and, when known, the next opening time, and offers no service.
2. **Given** a customer taps a service, **When** the server refuses because the branch just
   closed, the daily limit is reached or the service is no longer active, **Then** the kiosk
   shows the matching message in the customer's language, then returns to the start.
3. **Given** the server refuses with any other error, **When** it happens, **Then** the kiosk
   shows a generic "service unavailable" message and returns to the start.
4. **Given** nobody touched the kiosk for the idle timeout, **When** the timeout passes,
   **Then** the kiosk shows the idle screen in the bank's chosen mode (logo, background, or
   the services screen itself), in the default language; a touch leaves it.

---

### User Story 6 - The kiosk is on the touchscreen after installation (Priority: P6)

A technician installs a branch machine from the offline installer. After the reboot, the
new kiosk UI is on the touchscreen and the TV app on the TV, with no manual step.

**Why this priority**: Needed to ship, but only once the app itself works.

**Independent Test**: Build the ISO, install it in a VM with two screens, reboot, and check
that the kiosk app shows the new UI on the kiosk screen and reaches the server.

**Acceptance Scenarios**:

1. **Given** a fresh install, **When** the machine boots, **Then** the kiosk app shows the
   new UI on the kiosk screen and is restarted if it crashes.
2. **Given** a single-screen machine without the screen manager, **When** it boots, **Then**
   the kiosk app runs full screen.
3. **Given** the installation, **When** it finishes, **Then** the kiosk configuration file
   (`/etc/bank-queue/kiosk.conf`) holds the server address and the printer, and the kiosk
   reaches the server through it.
4. **Given** the first-run setup wizard, **When** the new UI is installed, **Then** the
   wizard still works as before.

---

### Edge Cases

- No active service (all disabled or none created): the kiosk shows the "service unavailable"
  message instead of an empty screen.
- More services than fit the template (for example 12 in large buttons): all stay reachable
  (scroll or smaller buttons); none is hidden.
- Very long service name or welcome text, especially in French: text wraps or shrinks, it is
  never cut mid-word without an ellipsis.
- The server answers slowly (over 5 seconds) to a ticket request: the kiosk shows that it is
  working and blocks other taps; if no answer comes within 10 seconds it shows the
  "service unavailable" message. A late answer does not show a ticket to the next customer.
- The configured default language is not among the offered languages: the first offered
  language is used.
- The template or idle mode has a value the kiosk does not know: it uses the default (grid,
  logo).
- A service is disabled while its button is on screen: the button disappears at the next
  update; a tap before that gets the "service no longer active" message.
- The branch closes while a customer is on the ticket screen: the ticket stays shown until
  the timeout, then the closed screen shows.
- A logo or background is missing or still downloading: the kiosk shows the brand name and
  plain theme colours.
- A touch lands while the kiosk switches screens: it never issues a ticket for a service the
  customer did not see.

## Requirements *(mandatory)*

### Functional Requirements

**Taking a ticket**

- **FR-001**: The kiosk MUST show one button per active service of the branch, ordered as
  set by the admin, with the service's name, colour and icon.
- **FR-002**: Tapping a service MUST ask the branch server to issue a ticket for that service,
  in the priority category the customer chose (FR-008), print it, and show the number the
  server returned. The kiosk MUST NOT number tickets itself.
- **FR-003**: The ticket screen MUST show the ticket number, the service name and, when the
  bank enables them, the number of people ahead and the estimated wait in minutes.
- **FR-004**: The ticket screen MUST return to the start after 8 seconds, or at once when
  the customer taps "OK". When printing failed, it MUST say so, ask the customer to note the
  number, and stay 20 seconds (the "OK" button still closes it).
- **FR-005**: While a ticket request is pending, the kiosk MUST show that it is working and
  ignore further taps, so one tap gives at most one ticket.
- **FR-006**: Each service button MUST show the current waiting count and estimated wait for
  that service when the bank enables them, and keep them current without polling.
- **FR-007**: Service names MUST be shown in the customer's language, from the service's
  `{fr, en, ar}` name, falling back as in FR-014.
- **FR-008**: When the branch has priority categories, the kiosk MUST show a category choice
  after the service, in the customer's language; its first choice issues a normal ticket.
  When it has none, the tap on the service issues the ticket directly.

**Language**

- **FR-010**: The kiosk MUST offer the languages and order set by the bank (from ar, fr, en)
  and start in the bank's default language.
- **FR-011**: All screen texts MUST come from the bank's text catalog and settings for the
  kiosk; the kiosk MUST contain no customer-facing literal text, except as the fallback the
  catalog defines.
- **FR-012**: Arabic MUST be laid out right to left with the bank's Arabic font; other
  languages left to right with the bank's Latin font.
- **FR-013**: The kiosk MUST return to the default language when it returns to the start.
- **FR-014**: A text missing in the chosen language MUST fall back to the default language,
  then to the catalog's default.

**Branding and templates**

- **FR-020**: The kiosk MUST apply the bank's theme colours, brand name, logo, background,
  fonts and welcome text, and the product defaults for any unset value.
- **FR-021**: The kiosk MUST lay out services in the template chosen by the bank: grid, list
  or large buttons, matching the admin preview.
- **FR-022**: The kiosk code MUST contain no bank-specific colours, texts, fonts or logos.
- **FR-023**: Images and fonts MUST be stored in a local cache and used only after their
  checksum matches the one the server announced.
- **FR-024**: Setting, text, service and asset changes MUST reach the kiosk within 5 seconds
  through the server's change notifications, without restart.

**Live state and offline**

- **FR-030**: The kiosk MUST follow the server's change notifications and, on each
  notification, connect and reconnect, re-read the full kiosk state.
- **FR-031**: When the server is unreachable, the kiosk MUST keep the last known state on
  screen, show an offline marker, and retry with a delay growing from 1 s to 30 s.
- **FR-032**: The kiosk MUST treat 45 seconds without any message from the server as a lost
  connection.
- **FR-033**: The kiosk MUST keep its last known state across restarts and start from it when
  the server is unreachable.
- **FR-034**: While offline, tapping a service MUST show the offline message and MUST NOT
  queue the request for later.
- **FR-035**: Every time the kiosk shows MUST follow the server's clock.

**Closed, errors and idle**

- **FR-040**: When the server reports the branch closed, the kiosk MUST show the closed
  message with the next opening time when known, and no service buttons.
- **FR-041**: The kiosk MUST show a distinct message for each refusal the server can give a
  ticket request: branch closed, daily limit reached, service inactive; and a generic message
  for any other failure or a request with no answer within 10 seconds.
- **FR-042**: After the bank's idle timeout without a touch, the kiosk MUST show the idle
  screen in the bank's idle mode and reset to the default language; a touch MUST leave it
  without issuing a ticket.

**Deployment**

- **FR-050**: The kiosk UI MUST be built by `build-qt-apps.sh` into the existing kiosk app
  (`apps/ticket-reservation`) and installed with it; no second kiosk binary.
- **FR-051**: The screen manager MUST run the kiosk app on the kiosk screen; without the
  screen manager, the single-screen fallback MUST run the kiosk app.
- **FR-052**: The first-run setup wizard MUST keep working.
- **FR-053**: Any new build or runtime package the kiosk needs (Qt Quick modules) MUST be part
  of the offline installer's `custom-debs`. Installation, start-up and the screen-manager
  wiring already work and MUST NOT change otherwise.

**Known bugs** (fixed here unless jiro fixed them first)

- **FR-054**: When reading the kiosk state fails while the change stream is still connected
  (a server error or an unreadable answer), the kiosk MUST retry the read with the same
  1 s → 30 s backoff, instead of staying offline until the next change notification.
- **FR-055**: The printed ticket MUST print every character the printer's code page has
  (for example the typographic apostrophe `’`, `€`, `œ`) as that character. Only characters
  the code page lacks may print as a replacement.

**Quality**

- **FR-060**: The kiosk's logic (state from the server, ticket requests and their errors,
  language, template and idle choice) MUST be testable automatically without a screen.

### Key Entities

- **Service**: what a customer can queue for. Name per language, ticket code, colour,
  icon, order, active flag, and its live waiting count and estimated wait.
- **Ticket**: what the customer receives. Number as issued by the server, service, people
  ahead, estimated wait, time issued.
- **Kiosk state**: everything the kiosk shows. Services, queues, open/closed with reason,
  the kiosk's settings (template, languages, default language, welcome text, idle timeout,
  idle mode, what to show), brand and theme, texts, assets, server time. Kept across
  restarts.
- **Asset**: an image or font the bank uploaded (logo, background, service icon, font),
  identified by id and checksum.
- **Priority category**: a customer group served first (for example elderly or pregnant).
  Name per language and order. The kiosk offers a "normal ticket" choice first.
- **Kiosk configuration**: the local file (`/etc/bank-queue/kiosk.conf`) with the server
  address, the branch (empty: the server's only branch) and the printer device.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A first-time customer gets a ticket number in 2 taps or fewer when the kiosk
  offers one language, and 3 taps or fewer with a language choice.
- **SC-002**: The ticket number is on screen within 2 seconds of the tap on a normal branch
  network.
- **SC-003**: 100 % of tickets shown on the kiosk exist on the server with the same number;
  no tap issues two tickets.
- **SC-004**: A change saved in the admin (branding, template, texts, services) shows on the
  kiosk within 5 seconds.
- **SC-005**: After a network loss, the kiosk never shows a blank or broken screen; it is
  back to live data within 30 seconds of the server returning.
- **SC-006**: Every screen in every offered language shows no missing text and no key name;
  Arabic screens are fully mirrored.
- **SC-007**: For the same settings, the kiosk and the admin preview show the same template,
  colours, texts and order of services.
- **SC-008**: A freshly installed machine shows the new kiosk on the kiosk screen after its
  first reboot, with no manual step.

## Assumptions

- **Printing exists** (jiro's `ticket_printer`, `ticket.*` settings). This epic keeps it as
  is and only shows its result; checking a real printer stays on jiro's TODO.
- **One branch per server**: the kiosk talks to the server of its own branch (branch 1).
- **The server is the Go API** on `jiro-claude`, reached through the branch's local web
  server. Where the Go API and the contract differ, the contract wins and the gap is added to
  `contracts/go-api-mismatches.md`; nothing is quietly adapted to Go's shapes.
- **The ticket number is shown exactly as the server formats it** (for example "A045").
  The kiosk does not reformat it.
- **The kiosk request carries the branch and the customer's language** as the contract
  defines; a server that ignores them is fine.
- **The kiosk is unauthenticated** on the branch LAN, as the constitution says. It never asks
  for or shows personal data.
- **The touchscreen is the only input**: no keyboard, no mouse cursor shown.
- **Touch mapping** to the right screen on real hardware is a manual check, written in the
  kiosk README.
- **The visual reference** is the admin kiosk preview; where they differ, they are brought
  into line.
- **Jiro's kiosk code is the base.** `api_client`, `texts` and `ticket_printer` are reused
  and extended (state cache, assets); only the Widgets screen (`kiosk_window`) is replaced.
  The two bugs found in review are FR-054 and FR-055. If jiro fixes them first, those
  requirements are already met and their tasks are dropped.
