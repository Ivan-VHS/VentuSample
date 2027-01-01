import test from "node:test";import assert from "node:assert/strict";import{readFileSync}from"node:fs";
const c=JSON.parse(readFileSync(new URL("../reaper-runtime.adoption.v1.json",import.meta.url),"utf8"));
test("Reaper governs all five source formats",()=>{assert.equal(c.runtime_authority.mandatory,true);assert.deepEqual(Object.keys(c.format_routes).sort(),[".gdr",".ka",".most",".opl",".ptl"]);});
test("real-time DSP stays outside general-purpose runtime FFI",()=>{assert.equal(c.host_boundary.realtime_callback_ffi_default,"denied");assert.equal(c.host_boundary.offline_jobs_must_be_bounded,true);});
