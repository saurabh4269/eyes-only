# Closed Loop: verified sources

Date accessed for everything below: **2026-12-15**. Every quote was copied from the page as opened that day. Anything not opened and read is marked **UNVERIFIED**.

## Summary (10 lines)

1. **EU law:** Article **6(1)(c)/(d)** of Regulation (EU) 2019/2144 requires all motor vehicles to have DDAW and ADDW. The privacy rule is **Art. 6(3)**: no continuous recording or retention beyond what is needed "within the closed-loop system", no access by third parties "at any time", and "immediately deleted after processing".
2. **"No biometric data" is NOT in Art. 6(3).** It appears in Recital (10) of 2019/2144 and, as binding text, in point 2.3.1 of Annex I Part 1 of both delegated regulations, 2021/1341 (DDAW) and 2023/2590 (ADDW).
3. **Annex II dates** (M1, M2, M3, N1, N2, N3). DDAW (E2, code B): new types 6 Jul 2022, all new registrations 7 Jul 2024. ADDW (E3, code C): new types 7 Jul 2024, all new registrations 7 Jul 2026.
4. **2023/2590 point 2.3.1** says the ADDW camera is allowed but identification is not: "does not forbid the ADDW system to use data from the camera(s) … it forbids the identification of the person".
5. **Both delegated regulations require a failure warning**, including for camera or sensor obscuration. DDAW is 3.5.1–3.5.3. ADDW is 3.5.1.1–3.5.1.3: "no light is measured by the sensor" must count as obscuration and trigger the warning.
6. **Reuters**, "Tesla workers shared sensitive images recorded by customer cars", 6 Apr 2023 (Stecklow, Cunningham, Jin). It covers the car's cameras in general. The article never mentions the cabin camera.
7. **FTC v. GM/OnStar:** proposed order announced **16 Jan 2025**, final order announced **14 Jan 2026**. It bans sharing geolocation and driver-behaviour data with consumer reporting agencies for **5 years**, and the order lasts **20 years**. The case is about location and driving data, not camera data.
8. **Euro NCAP:** the direct Driver State Monitoring assessment is "implemented from January 2023" in the Safety Assist, Safe Driving protocol (v10.2, "Implementation 2023").
9. **Extra incident:** 404 Media (Sep 2025) reported that a hacker reached Nexar's dashcam video database. It included an inward-facing rideshare camera "with clearly visible faces". This was an aftermarket dashcam, not an OEM driver-monitoring camera.
10. **What NOT to claim** is listed at the bottom. The two main ones: don't put the biometric ban in Art. 6(3), and don't call Tesla a "cabin camera" leak.

---

## 1. Regulation (EU) 2019/2144 (General Safety Regulation)

- URL (OJ text, HTML): https://eur-lex.europa.eu/legal-content/EN/TXT/HTML/?uri=CELEX:32019R2144
- Title: Regulation (EU) 2019/2144 of the European Parliament and of the Council of 27 November 2019 on type-approval requirements for motor vehicles … as regards their general safety and the protection of vehicle occupants and vulnerable road users. Done at Strasbourg, 27 November 2019.
- Version read: the original OJ text. I did not open a consolidated version. The E2 and E3 rows of Annex II were later replaced by the two delegated regulations below, which kept codes B and C (see §2).

### 1a. Which article requires DDAW and ADDW: **Article 6(1)(c) and (d)**
> "Article 6 — Advanced vehicle systems for all motor vehicle categories
> 1. Motor vehicles shall be equipped with the following advanced vehicle systems: … (c) driver drowsiness and attention warning; (d) advanced driver distraction warning; …"

Definitions are in **Article 3**, points (5) and (6):
> "(5) 'driver drowsiness and attention warning' means a system that assesses the driver's alertness through vehicle systems analysis and warns the driver if needed;"
> "(6) 'advanced driver distraction warning' means a system that helps the driver to continue to pay attention to the traffic situation and that warns the driver when he or she is distracted;"

Note: the DDAW definition says "vehicle systems analysis", so DDAW does not have to use a camera (steering-based systems count). ADDW is gaze-based in the delegated act, so in practice it uses a camera.

### 1b. The privacy text: **Article 6(3)** (exact wording)
> "3. Driver drowsiness and attention warning and advanced driver distraction warning systems shall be designed in such a way that those systems do not continuously record nor retain any data other than what is necessary in relation to the purposes for which they were collected or otherwise processed within the closed-loop system. Furthermore, those data shall not be accessible or made available to third parties at any time and shall be immediately deleted after processing. Those systems shall also be designed to avoid overlap and shall not prompt the driver separately and concurrently or in a confusing manner where one action triggers both systems."

Checking your recollection against the text:
- "must not continuously record or retain data beyond what's necessary … within the closed-loop system": **correct**, Art. 6(3), first sentence.
- "not accessible to third parties": **correct**. The exact words are "shall not be accessible or made available to third parties at any time".
- "deleted immediately after processing": **correct**. The exact words are "shall be immediately deleted after processing".
- "must function without biometric data": **not in Art. 6(3).** It appears in:
  - **Recital (10)** (not binding): "Any such safety systems should function without the use of any kind of biometric information of drivers or passengers, including facial recognition."
  - Binding: **2021/1341 Annex I Part 1, point 2.3.1** and **2023/2590 Annex I Part 1, point 2.3.1** (quoted in §2).

**Recital (14)** is related (not binding):
> "Event data recorders should operate on a closed-loop system, in which the data stored is overwritten, and which does not allow the vehicle or holder to be identified. In addition, the driver drowsiness and attention warning or advanced driver distraction warning should not continuously record nor retain any data other than what is necessary … within the closed-loop system."

(For contrast, **Art. 6(4)(c)(i)** requires event data recorders to "operate on a closed-loop system".)

### 1c. Annex II application dates
Annex II rows (original text):
> "E2 Driver drowsiness and attention warning | … | B | B | B | B | B | B |" (columns M1, M2, M3, N1, N2, N3)
> "E3 Advanced driver distraction warning | Distraction avoidance by technical means may also be taken into consideration | C | C | C | C | C | C |"

Code key in the Annex II notes:
> "B: Date for refusal to grant EU type-approval: 6 July 2022"
> "C: Date for refusal to grant EU type-approval: 7 July 2024"

In the same notes, the matching registration-prohibition dates are 7 July 2024 (B), 7 July 2026 (C) and 7 January 2029 (D):
> "Date for the prohibition of the registration of vehicles, as well as the placing on the market and entry into service of components and separate technical units: 7 July 2024 … 7 July 2026 … 7 January 2029"

| System | Annex II code | New types (refusal of EU type-approval) | All new vehicles (registration prohibited) |
|---|---|---|---|
| DDAW (E2) | B | **6 July 2022** | **7 July 2024** |
| ADDW (E3) | C | **7 July 2024** | **7 July 2026** |

Caveat: the extracted page flattens the notes table. I matched each registration date to its code by its order in the notes (B, C, D). That is the standard reading, and two other facts support it: 2023/2590 Article 5 applies the ADDW rules "from 7 July 2024", and recital (6) ties ADDW to 7 July 2024 "as described in Annex II".

The Regulation itself "shall apply from 6 July 2022" (Article 19).

---

## 2. Delegated regulations

### 2a. Commission Delegated Regulation (EU) **2021/1341** (DDAW)
- URL: https://eur-lex.europa.eu/legal-content/EN/TXT/HTML/?uri=CELEX:32021R1341
- Title (confirmed): "COMMISSION DELEGATED REGULATION (EU) 2021/1341 of 23 April 2021 supplementing Regulation (EU) 2019/2144 … by laying down detailed rules concerning the specific test procedures and technical requirements for the type-approval of motor vehicles with regard to their driver drowsiness and attention warning systems and amending Annex II to that Regulation". OJ L 292, 16.8.2021, p. 4.
- Applies: "It shall apply from 6 July 2022." Annex II replaces row E2 and keeps "B | B | B | B | B | B".

Privacy (Annex I, Part 1, §2.3 "Privacy and data protection"):
> "2.3.1. The DDAW system shall function in normal operation mode without the use of biometric information, including facial recognition, of any vehicle occupants."
> "2.3.2. The DDAW system shall be designed in such a way that it shall only continuously record and retain data necessary for the system to function and operate within a closed-loop system."
> "2.3.3. Any processing of personal data shall be carried out in accordance with Union data protection law."

Failure warning (Annex I, Part 1, §3.5 "DDAW failure warning"):
> "3.5.1. A constant visual failure warning signal (e.g. warning reflecting the relevant Diagnostic Trouble Codes (DTC) for the system, tell-tale, pop-up message, etc.) shall be provided when there is a failure detected in the DDAW system as a result of which the DDAW system does not meet the requirements of this Annex."
> "3.5.2. There shall not be an appreciable time interval between each DDAW self-check, and subsequently there shall not be a delay in displaying the failure warning signal, in the case of an electrically detectable failure."
> "3.5.3. Upon detection of a non-electrical failure condition (e.g. sensor obscuration, excluding temporary obscuration such as caused by sun glare), the failure warning signal as laid down in point 3.5.1. shall be displayed."

Deactivation (§3.1.1):
> "It shall not be possible for the driver to manually deactivate the DDAW system. It may however be possible for the driver to manually deactivate the DDAW system HMI warnings."

Tamper resistance (§3.6.2): the means "to protect against simple unauthorised modification of the operation of the failure warning signal" must be outlined confidentially at type-approval.

### 2b. Commission Delegated Regulation (EU) **2023/2590** (ADDW)
- URL: https://eur-lex.europa.eu/legal-content/EN/TXT/HTML/?uri=CELEX:32023R2590
- Title (confirmed): "COMMISSION DELEGATED REGULATION (EU) 2023/2590 of 13 July 2023 supplementing Regulation (EU) 2019/2144 … by laying down detailed rules concerning the specific test procedures and technical requirements for the type-approval of certain motor vehicles with regard to their advanced driver distraction warning systems and amending that Regulation". OJ Series L, 2023/2590, 22.11.2023.
- Applies (Art. 5): "It shall apply from 7 July 2024. However, from 1 January 2024, national authorities shall not refuse to grant EU type approval for a new type of vehicle … where the vehicle concerned complies with this Regulation, if a manufacturer so requests." Annex II replaces row E3 and keeps "C | C | C | C | C | C".
- Scope (Art. 1): "motor vehicles of categories M and N".

General requirement (Annex I, Part 1, §2.1):
> "An ADDW system shall determine when the driver's visual attention is not directed towards the driving tasks and alert the driver through the vehicle human–machine interface."

Privacy (Annex I, Part 1, §2.3). **This is the strongest quote for the project:**
> "2.3.1. The ADDW system shall function without relying on biometric personal data of any vehicle occupants. In this context, the biometric personal data is resulting from specific technical processing relating to the physical, physiological or behavioural characteristics of a natural person, which allow or confirm the unique identification of that natural person, such as facial images or dactyloscopic data. This requirement does not forbid the ADDW system to use data from the camera(s) equipped in the vehicle, it forbids the identification of the person by the ADDW system."
> "2.3.2. The ADDW system shall be designed in such a way that it shall only continuously record and retain data necessary for the system to function and operate within a closed-loop system."
> "2.3.3. Any processing of personal data shall be carried out in accordance with Union data protection law."

Warning triggers (§3.3.2.1): a warning is required when "vehicle's speed at 50 km/h or above" and "the gaze of the driver in the Area 3 last for a maximum time of 3,5 seconds in the nominal situation". §3.3.2.2 covers 20 km/h and above with 6 seconds.

Failure warning (Annex I, Part 1, §3.5 "ADDW system failure warning"):
> "3.5.1.1 Upon detection of permanent failure in the ADDW system, a constant visual failure warning signal shall be provided."
> "3.5.1.2. There shall be at least one ADDW initial self-check completed before the ADDW is operational. Subsequently a failure warning signal shall be indicated to the driver in the case of an electrically detectable failure."
> "3.5.1.3. The system shall recognise a non-temporary sensor obscuration event and deliver the failure warning signal as laid down in point 3.5.1.1 which shall be displayed. A sensor obscuration event covers at a minimum in the event when no light is measured by the sensor when the ADDW system is activated."
> "3.5.2.1. Upon detection of a temporary non-electrical failure condition, the failure warning signal as laid down in point 3.5.1 may be displayed."

Deactivation (§3.1.2): "It shall be possible for the driver to manually deactivate either the ADDW warning or the ADDW system …"

Future work (recital 3): the Commission will "adopt by July 2027 requirements which will follow the technological progress of ADDW systems".

What this means for Closed Loop: a camera DMS that (i) never identifies the driver, (ii) keeps frames only inside the closed loop, (iii) is not accessible to third parties, (iv) deletes frames right after processing, and (v) shows a failure warning when the camera fails or sees no light matches 2019/2144 Art. 6(3) plus 2023/2590 §§2.3 and 3.5 point by point. Mapping requirements to design features is fine. **Do not claim the project is "compliant" or "type-approvable"**, because that needs a type-approval test.

---

## 3. Reuters, April 2023 (Tesla employees shared car-camera recordings)

- URL: https://www.reuters.com/technology/tesla-workers-shared-sensitive-images-recorded-by-customer-cars-2023-04-06/
- Headline (from the page's h1): **"Tesla workers shared sensitive images recorded by customer cars"** (labelled "Special Report" in syndication)
- Byline: Steve Stecklow, Waylon Cunningham, Hyunjoo Jin
- Date: dateline "LONDON/SAN FRANCISCO, April 6 (Reuters)". The page metadata says published 2023-04-06T21:47:42Z, updated April 7, 2023.
- How it was read: reuters.com blocks plain fetching (401/CAPTCHA). I opened it in a real browser (Playwright) and read the article text.

Quotes:
> "But between 2019 and 2022, groups of Tesla employees privately shared via an internal messaging system sometimes highly invasive videos and images recorded by customers' car cameras, according to interviews by Reuters with nine former employees."
> "Some of the recordings caught Tesla customers in embarrassing situations. One ex-employee described a video of a man approaching a vehicle completely naked."
> "Tesla states in its online "Customer Privacy Notice" that its "camera recordings remain anonymous and are not linked to you or your vehicle." But seven former employees told Reuters the computer program they used at work could show the location of recordings – which potentially could reveal where a Tesla owner lived."
> "One ex-employee also said that some recordings appeared to have been made when cars were parked and turned off."
> "We could see inside people's garages and their private properties," said another former employee.

**Important:** I searched the full article body (63 paragraphs) for "cabin", "interior camera" and "inside the car" and found **no** matches. The story is about the car's cameras in general, mostly exterior and Autopilot cameras. Do **not** describe it as an in-cabin or driver-monitoring camera leak. Safe framing: "camera recordings from customers' cars were shared among employees (Reuters, 6 Apr 2023)".

Related follow-up (headline and date from the search snippet only; I did not open the article, so it is UNVERIFIED): Reuters, 14 Apr 2023, "Two U.S. Senators write to Tesla CEO Elon Musk after Reuters probe", https://www.reuters.com/business/autos-transportation/two-us-senators-write-tesla-ceo-elon-musk-after-reuters-probe-2023-04-14/

---

## 4. FTC v. General Motors / OnStar

### 4a. Proposed order: **16 January 2025**
- URL: https://www.ftc.gov/news-events/news/press-releases/2025/01/ftc-takes-action-against-general-motors-sharing-drivers-precise-location-driving-behavior-data
- Page date: January 16, 2025. Subhead: "Under proposed order, GM and OnStar will be banned for five years from disclosing geolocation and driver behavior data to consumer reporting agencies"
> "Under a proposed order settling the FTC's allegations, General Motors LLC, General Motors Holdings LLC, and OnStar LLC … will be banned for five years from disclosing consumers' sensitive geolocation and driver behavior data to consumer reporting agencies."
> "GM failed to clearly disclose … that their geolocation and driving behavior data—such as every instance of hard braking, late night driving, and speeding—would be sold to consumer reporting agencies. These consumer reporting agencies used the sensitive information GM provided to compile credit reports on consumers, which were used by insurance companies to deny insurance and set rates."
> "During a closed meeting, the Commission voted 3-0-2 to accept the proposed consent agreement for public comment."

### 4b. Final order: **14 January 2026** (your guess of January 2026 is correct)
- URL: https://www.ftc.gov/news-events/news/press-releases/2026/01/ftc-finalizes-order-settling-allegations-gm-onstar-collected-sold-geolocation-data-without-consumers
- Headline: "FTC Finalizes Order Settling Allegations that GM and OnStar Collected and Sold Geolocation Data Without Consumers' Informed Consent". Page date: **January 14, 2026**. Order PDF linked from the page: https://www.ftc.gov/system/files/ftc_gov/pdf/GMAdminOrderDec2025.pdf (I did not open the PDF).
> "The final order approved by the Commission imposes a five-year ban on GM disclosing consumers' geolocation and driver behavior data to consumer reporting agencies. … And for the entire 20-year life of the order, GM will be required to: obtain affirmative express consent from consumers prior to collecting, using, or sharing connected vehicle data …; create a way for all U.S. consumers to request a copy of their data and seek its deletion; give consumers the ability to disable the collection of precise geolocation data …; and provide a way for consumers to opt out of the collection of geolocation and driver behavior data, with some limited exceptions."
> "The Commission voted 2-0 to approve the final order and complaint as well as provide responses to commenters."

What it bans and for how long: a **5-year** ban on disclosing geolocation and driver-behaviour data to **consumer reporting agencies**, plus **20 years** of consent, access, deletion and opt-out duties. It is about connected-vehicle location and driving data, **not camera footage**. Use it as "car data flowing out of the vehicle causes real harm", not as a camera incident.

---

## 5. Euro NCAP driver monitoring

- Protocol PDF: https://cdn.euroncap.com/cars/assets/euro_ncap_assessment_protocol_sa_safe_driving_v102_f7f2eaaa04.pdf
  - Title page: "ASSESSMENT PROTOCOL – SAFETY ASSIST — SAFE DRIVING — Implementation 2023 — Version 10.2 — June 2023"; section "3.5 Driver State Monitoring".
  > "Euro NCAP envisages an incentive for driver monitoring systems that effectively detect impaired and distracted driving and give appropriate warning and take effective action e.g. increasing sensitivity of ADAS systems or initiating a safe evasive manoeuvre."
  > "For the evaluation of Driver State Monitoring systems (DMS), Euro NCAP requires a dossier from the OEM containing a detailed technical assessment."
- Euro NCAP ESV paper: https://cdn.euroncap.com/cars/assets/27esv_000286_57279acaf9.pdf
  > "Euro NCAP has developed a Test and Assessment protocol to measure the performance of direct Driver State Monitoring (DSM) systems, which is implemented from January 2023 as part of the Safety Assist – Safe Driving protocol of the star rating."

One line you can use: *Since January 2023, Euro NCAP's Safety Assist, Safe Driving protocol (v10.x, "Implementation 2023") awards points for direct driver state monitoring.* I did not check the 2026 protocol changes, so don't quote 2026 point values.

---

## 6. Other in-cabin camera footage incident (optional)

**Nexar dashcam database breach (aftermarket dashcam, not an OEM DMS)**
- 404 Media: https://www.404media.co/this-company-turns-dashcams-into-virtual-cctv-cameras-then-hackers-got-in/ (the search result date is 4 Sep 2025; the page I could read is a paywalled preview, and the inward-camera quote below is from that preview)
> "A hacker has broken into Nexar … and accessed a database of terabytes of video recordings taken from cameras in drivers' cars."
> "A parent in a car soothing a baby. A man whistling along to the radio. Another person on a Facetime call."
- Malwarebytes write-up citing 404 Media: https://www.malwarebytes.com/blog/news/2025/09/nexar-dashcam-video-database-hacked (Sep 2025)
- The specific inward-facing quote ("In one clip … a Nexar camera is faced inwards for a car, capturing what appears to be a rideshare driver picking up passengers. Like in many other videos, people's faces are clearly visible.") comes from the 404 Media extract I read. Treat it as verified at the preview level only, because the full article is paywalled.

Safe framing: "In 2025 a hacker reached a dashcam company's cloud video store, including inward-facing cabin footage (404 Media)." It is a cloud-storage breach of an aftermarket product. It shows what happens when cabin frames leave the device, which is exactly what Closed Loop prevents.

I did not find a clearly sourced leak from an OEM factory-fitted driver-monitoring camera, and I am not claiming one exists.

---

## What NOT to claim

1. **Don't say Art. 6(3) bans biometric data.** Art. 6(3) covers retention, third-party access and deletion. The biometric ban is Recital 10 (non-binding) plus point 2.3.1 of 2021/1341 and 2023/2590 (binding).
2. **Don't call the Tesla Reuters story a "cabin camera" or "driver-monitoring camera" leak.** The article says "customers' car cameras" and never mentions the cabin.
3. **Don't say ADDW was mandatory for all new cars in 2024.** 7 July 2024 is for new types. All new registrations follow on **7 July 2026**. DDAW is 6 Jul 2022 (new types) and 7 Jul 2024 (all new registrations).
4. **Don't say the GM case was about cameras,** or that the GM ban lasts 20 years. The ban is **5 years**. The order lasts 20 years. Proposed 16 Jan 2025, final 14 Jan 2026.
5. **Don't say EU law bans cameras in DMS.** 2023/2590 §2.3.1 explicitly allows camera data and forbids identification.
6. **Don't say "certified" or "compliant".** Say "designed to the Art. 6(3) / 2023/2590 §2.3 principles".
7. **Don't say DDAW must use a camera.** The definition is "through vehicle systems analysis".
8. **Don't quote Euro NCAP 2026 point values** (not checked).

## UNVERIFIED
- Reuters follow-up of 14 Apr 2023 (senators' letter): known from the search snippet only, not opened.
- The FTC final order PDF itself was not opened. The press release was.
- Consolidated text of 2019/2144 was not opened. I relied on the original OJ text plus the two delegated acts that replaced rows E2 and E3.
