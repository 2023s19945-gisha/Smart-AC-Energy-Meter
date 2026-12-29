# Changelog

## Documentation edition — 2026-12-21

- Retained the supplied AVR C firmware and KiCad v1.2 schematic/PCB unchanged.
- Expanded README, user guide, firmware guide, calibration workflow, test results and illustrated technical report.
- Added the latest photo set, corrected prior enclosure misclassification, gave real photographs descriptive names and rotated selected views for readability. Removed duplicate phone gallery screenshot (unrelated thumbnails/UI) and redundant older copies of the same views.
- Separated the 3D-print concept from real evidence; kept the supplied video.
- Exported schematic and PCB layer PDFs and a component BOM from the original KiCad netlist.
- Ran KiCad ERC and DRC, documented unresolved errors/warnings and proposed corrections. No PCB edits or fabrication approval.
- Added a new Makefile and a minimal compatible hardware TWI helper; dry-run verified only, target compile and run not verified. Original I²C library and project-specific Makefile were not supplied.
- Archived the previous report, presentation and manual as historical documents; use the new documentation for current conclusions.

## Supplied baseline

Existing tested educational prototype as presented by the author. Original code calculates RMS voltage/current, apparent power, energy increments, threshold indications, maxima and EEPROM checkpoints. The archived source is not a power-factor or true-watt implementation.
