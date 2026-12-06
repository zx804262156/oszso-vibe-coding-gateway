#pragma once

// Dark console theme layered on top of the existing web UI.  Keeping this
// separate lets the HTML/JS layout continue to evolve without duplicating it.
static const char WEB_UI_DARK_OVERRIDE[] PROGMEM = R"HTML(
<style id="oszso-dark-theme">
:root{--bg:#07101f;--card:#0f1b2e;--text:#edf5ff;--muted:#9db0ce;--blue:#35b8ff;--line:#294465;--ok:#35df72}
body{background:radial-gradient(circle at 0 0,#172b50 0,#0a1427 38%,#050b16 100%)!important;color:var(--text)!important}
header{background:linear-gradient(120deg,#0c1730,#102f63)!important;border-bottom:1px solid #31527f;box-shadow:0 8px 28px #0007!important}
header small,.muted{color:#9db0ce!important}
.card,.mapping-board{background:linear-gradient(145deg,#101d32f5,#0b1526f5)!important;border-color:#294465!important;color:var(--text)!important;box-shadow:0 18px 42px #0005!important}
.title h2,.mapping-board .board-head h2,.mapping-card .mapping-card-head,.mapping-board .voice-note b{color:#f4f8ff!important}
.mapping-board .board-head p,.mapping-board .mapping-legend,.mapping-card .mapping-card-head small{color:#9db0ce!important}
.mapping-board .board-center:before{background:radial-gradient(ellipse,#19345b 0%,#101f37 45%,transparent 72%)!important}
.mapping-card{background:#12223a!important;border-color:#355475!important;color:#edf5ff!important}
.mapping-card:hover{border-color:#3dbdff!important;box-shadow:0 8px 24px #1a9fe733!important}
.mapping-card.live{background:#14365a!important;border-color:#35b8ff!important;box-shadow:0 0 0 2px #35b8ff33,0 8px 24px #1487c633!important}
.mapping-card .mapping-action{background:#1a2d48!important;color:#a9bbd5!important}
.mapping-card .mapping-action b{color:#a9bbd5!important}.mapping-card .mapping-action span{color:#35c5ff!important}.mapping-card .mapping-action.off span{color:#7f91ad!important}
.mapping-board .voice-note{background:#152640!important;color:#a9bbd5!important}
.mapping-board .mapping-legend span{background:#35b8ff!important}
.state-item{background:linear-gradient(145deg,#132540,#0f1d31)!important;border-color:#294465!important}.state-item b{color:#9db0ce!important}.state-item span{color:#edf5ff!important}
.status-pill{background:#132540!important;border-color:#315176!important;color:#b7c9e3!important}.status-pill strong{color:#edf5ff!important}
.profile-card,.profile-card select,select,input[type=text],input[type=password]{background:#101f35!important;color:#edf5ff!important;border-color:#355475!important}
.profile-card .profile-meta{color:#9db0ce!important}
button.secondary{background:#1a2d48!important;color:#dceaff!important;border:1px solid #355475!important}.notice{background:#332c18!important;color:#f3d889!important;border-color:#68562a!important}
.logbox{background:#050b15!important;border:1px solid #294465!important;color:#b8c9df!important}
.kbd{background:#101d31!important;border:1px solid #294465}.kbdpane{background:#172945!important}.kbdtitle{color:#9db0ce!important}.kbdkey{background:#14253d!important;border-color:#355475!important;color:#e4efff!important}.kbdkey:hover{border-color:#35b8ff!important}.kbdkey.active{background:#176da7!important;border-color:#35b8ff!important;color:#fff!important}
.remote-panel{background:#0d192b!important;border-color:#294465!important}.content-stack>.card{box-shadow:0 12px 30px #0005!important}
.about-link{background:#eaf6ff!important;color:#0b4d81!important}
</style>
)HTML";
