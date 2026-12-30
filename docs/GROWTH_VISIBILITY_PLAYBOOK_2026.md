# VentuSample — search visibility, creator growth and measurement

**Scope:** public discovery, creator onboarding, reputation management and evidence-based product growth. No traffic, ranking or revenue increase is claimed without measurement.

## Product positioning
An offline-first native sample-creation and multitrack audio workstation built around explicit seeds, focused style profiles, bounded parameters and reproducible renders.

**Audience:** beatmakers, sample designers, music producers, audio developers and creators who need repeatable sample workflows.

**Search intent:** generate a sample with controlled parameters, understand the style/profile system, manage source chops, compare renders and export reproducible audio assets.

**Topic cluster:** hip-hop sample generator; offline sample creation; multitrack audio workstation; reproducible audio render; sample chopping and sound design.

**Creative and rights guardrail:** Describe audio generation only where implemented, distinguish deterministic seeded behavior from creative assistance, and do not claim licensed sample ownership, commercial rights, or supported formats that are not documented.

## SEO and Google visibility
- Keep the public landing page, README, quick-start, format compatibility notes, license/rights guidance and release notes aligned with the actual build.
- Publish workflow content that answers real creator questions: create a seeded sample, set tempo/key or other supported parameters, chop/import a source, compare versions, organize a pack and export a render.
- Use screenshots of the current application, with descriptive alt text and captions that explain the relevant workflow. Label mockups as concepts rather than live product screenshots.
- Give each public page a distinct useful title and description, semantic headings, one H1, descriptive navigation and useful internal links. Avoid keyword repetition and thin pages.
- Keep Open Graph and Twitter previews consistent with the visible product. Add structured data only for public facts shown on the page; do not fabricate ratings, sample-pack counts, supported plugins, customer stories or rights guarantees.
- Add canonical URLs and an XML sitemap only after the deployed domain, base path and redirect policy are confirmed. Verify the domain in Google Search Console and monitor indexing, queries, impressions, clicks and CTR.
- Do not promise Google indexing or high rankings; prioritize useful and crawlable content.

## Search bots and private surfaces
Allow crawlers to access public product pages, tutorials and release notes. Keep local project files, private sample libraries, source paths, account details, generated drafts and workbench/editor routes out of the public index. Use page-level `noindex` if an internal surface is accidentally hosted publicly. `robots.txt` is not a de-indexing guarantee. Do not block required CSS, JS or fonts for public pages.

## AMP
AMP is not necessary for the interactive audio workstation or generator. Do not rebuild the creative application in AMP. Consider it only for a future editorial guide when there is a real mobile publishing need and the AMP version maintains equivalent content, actions and canonical linkage. AMP itself does not guarantee better rankings.

## SERM — creator trust and support
Use verified public issues, release notes, support discussions and actual user reports as the reputation source. Answer support questions with exact version/build, reproduction steps, expected vs actual audio behavior, supported format, workaround and a linked fix where possible. Separate verified product capabilities from planned features. Do not fabricate testimonials, reviews, artist endorsements, sample origins or commercial-rights claims.

## SMM — practical creator distribution
Prioritize genuine demonstrations: parameter-to-render walkthroughs, before/after audio comparisons, chopping workflows and release notes. Publish the same verified feature in an appropriate format for creator communities, video/social channels and the GitHub release page. Use one relevant landing page per campaign and consistent UTM tags; avoid mass posting, bought engagement and unsolicited messages.

## CRM and creator lifecycle
Do not require registration for offline workflows unless a real service depends on it. Collect contact details only for explicit opt-in, beta access, release updates or support. Use pseudonymous lead IDs in the workbook and keep any direct contact information in an approved CRM with consent, purpose limitation, access control and retention policy. Lifecycle: visitor → opted-in creator → qualified evaluator → active producer → contributor / customer.

## ROI and KPIs
Measure successful first render, time-to-first-sample, repeat sessions, export completion, qualified feedback and support burden alongside attributable sales.
- CTR = clicks / impressions.
- Activation = successful first render / eligible onboarding sessions.
- Lead rate = opted-in leads / relevant sessions.
- CAC = attributable marketing and sales spend / new customers.
- ROAS = attributed revenue / advertising spend.
- ROI = (attributed gross profit − attributable campaign cost) / attributable campaign cost.
Count only attributed gross profit in ROI. Define the attribution window and do not treat downloads, likes or audio plays as revenue.

## Google Sheets workbook
Copy `growth/google_sheets_dashboard.gs` into **Extensions → Apps Script** in a new Google Sheet and run `setupGrowthWorkbook()`. It creates Campaigns, CRM, Reputation, Content and Dashboard tabs, calculates CTR, lead rate, CAC, ROAS and gross-profit ROI, and only operates on the active spreadsheet. Use consistent UTM parameters (`utm_source`, `utm_medium`, `utm_campaign`, optional `utm_content`). Do not store private audio files, credentials or unnecessary personal data in the sheet.

## Audit and rollout
Run `python growth/search_visibility_audit.py` from the repository root; pass `--strict` in release checks.

1. Validate the current feature, format and rights statements.
2. Publish one complete creator workflow with a real product screenshot and a sample render.
3. Confirm production domain, canonical paths, sitemap and Search Console.
4. Distribute one genuine feature demo with tagged landing links.
5. Review first-render activation, repeat use and feedback monthly before increasing paid spend.

**Primary conversion:** A producer follows a quick-start workflow, generates or imports a sample with documented settings, and exports a repeatable render.
