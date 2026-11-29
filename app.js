/* ============================================================================
   CAB EXPRESS INDIA - FRONTEND CLIENT
   • Clean, easy-to-read web client
   • Maps: OpenStreetMap + Leaflet (Nominatim geocoding & OSRM routing)
   • Logics & Persistence: 100% C++ Backend (Winsock HTTP Server)
   ============================================================================ */

const API_URL = '/';

// Indian Cities & Landmarks
const INDIAN_CITY_DATA = {
    pune: {
        name: "Pune",
        center: [18.5204, 73.8567],
        locations: {
            "Shaniwar Wada, Pune": [18.5196, 73.8553],
            "Pune Int. Airport (PNQ)": [18.5822, 73.9197],
            "Hinjawadi IT Park Phase 1": [18.5912, 73.7389],
            "Koregaon Park Main Road": [18.5362, 73.8940],
            "Viman Nagar Phoenix Marketcity": [18.5626, 73.9168],
            "FC Road, Shivajinagar": [18.5246, 73.8413]
        }
    },
    delhi: {
        name: "Delhi NCR",
        center: [28.6139, 77.2090],
        locations: {
            "Connaught Place, New Delhi": [28.6315, 77.2167],
            "IGI Airport Terminal 3": [28.5562, 77.1000],
            "Cyber City, Gurgaon": [28.4950, 77.0895],
            "Noida Sector 62": [28.6280, 77.3649],
            "India Gate, New Delhi": [28.6129, 77.2295]
        }
    },
    bengaluru: {
        name: "Bengaluru",
        center: [12.9716, 77.5946],
        locations: {
            "MG Road Metro Station": [12.9756, 77.6066],
            "Kempegowda Int. Airport (BLR)": [13.1986, 77.7066],
            "Electronic City Phase 1": [12.8452, 77.6602],
            "Indiranagar 100ft Road": [12.9784, 77.6408],
            "Whitefield ITPL": [12.9863, 77.7342]
        }
    },
    mumbai: {
        name: "Mumbai",
        center: [19.0760, 72.8777],
        locations: {
            "Marine Drive, Nariman Point": [18.9438, 72.8233],
            "Bandra Kurla Complex (BKC)": [19.0660, 72.8691],
            "Chhatrapati Shivaji Airport (BOM)": [19.0896, 72.8656],
            "Powai Hiranandani": [19.1197, 72.9051],
            "Juhu Beach, Santacruz": [19.0988, 72.8264]
        }
    },
    hyderabad: {
        name: "Hyderabad",
        center: [17.3850, 78.4867],
        locations: {
            "Hitec City Cyber Towers": [17.4504, 78.3808],
            "Rajiv Gandhi Int. Airport (HYD)": [17.2403, 78.4294],
            "Banjara Hills Road No 1": [17.4156, 78.4487],
            "Charminar, Old City": [17.3616, 78.4747]
        }
    }
};

// State
let currentUser = null;
let currentEstimatedDistanceKm = 0;
let selectedCabType = 'sedan';
let currentMap = null;
let pickupMarker = null;
let dropMarker = null;
let routePolyline = null;
let taxiAnimatedMarker = null;

// Hybrid Google Maps + Free Fallback State
let googleMapsApiKey = '';
let useGoogleMaps = false;
let gMap = null;
let gTrafficLayer = null;
let trafficEnabled = true;
let gPickupMarker = null;
let gDropMarker = null;
let gRoutePolylines = [];
let gTaxiMarker = null;
let lAltPolylines = [];
let selectedPickupPlace = null;
let selectedDropPlace = null;
let computedRoutesList = [];
let selectedRouteIndex = 0;
let activePinMode = null; // 'pickup' | 'drop' | null
let currentTileLayer = null;
let activeCustomerTrip = null;
let liveSyncInterval = null;
let lastCompletedReceiptTripId = null;
let lastFaresMap = null;

const CARPLAY_DARK_STYLES = [
    { elementType: "geometry", stylers: [{ color: "#0f172a" }] },
    { elementType: "labels.text.stroke", stylers: [{ color: "#0f172a" }] },
    { elementType: "labels.text.fill", stylers: [{ color: "#94a3b8" }] },
    { featureType: "administrative.locality", elementType: "labels.text.fill", stylers: [{ color: "#e2e8f0" }] },
    { feature: "poi", elementType: "labels.text.fill", stylers: [{ color: "#64748b" }] },
    { featureType: "poi.park", elementType: "geometry", stylers: [{ color: "#132a27" }] },
    { featureType: "road", elementType: "geometry", stylers: [{ color: "#1e293b" }] },
    { featureType: "road", elementType: "geometry.stroke", stylers: [{ color: "#0b1120" }] },
    { featureType: "road.highway", elementType: "geometry", stylers: [{ color: "#334155" }] },
    { featureType: "road.highway", elementType: "geometry.stroke", stylers: [{ color: "#1e293b" }] },
    { featureType: "road.highway", elementType: "labels.text.fill", stylers: [{ color: "#f8fafc" }] },
    { featureType: "transit", elementType: "geometry", stylers: [{ color: "#1e293b" }] },
    { featureType: "water", elementType: "geometry", stylers: [{ color: "#082f49" }] },
    { featureType: "water", elementType: "labels.text.fill", stylers: [{ color: "#38bdf8" }] }
];

let auditLogs = [
    { badge: 'user', category: 'C++ CORE', text: 'C++ Backend Engine connected. All SOLID OOP models active.', timestamp: new Date().toLocaleTimeString() }
];

// Taxi Icon for Leaflet Fallback Map
const taxiIcon = (typeof L !== 'undefined') ? L.divIcon({
    className: 'taxi-marker-icon',
    html: '<i class="fa-solid fa-taxi" style="color: #f59e0b; font-size: 26px; text-shadow: 0 0 10px rgba(0,0,0,0.8);"></i>',
    iconSize: [30, 30],
    iconAnchor: [15, 15]
}) : null;

// Toast notification helper
function showToast(message, type = 'info') {
    const container = document.getElementById('toastContainer');
    if (!container) return;

    const toast = document.createElement('div');
    toast.className = `toast ${type}`;
    
    let iconClass = 'fa-info-circle text-cyan';
    if (type === 'success') iconClass = 'fa-circle-check text-green';
    if (type === 'danger') iconClass = 'fa-triangle-exclamation text-red';
    if (type === 'warning') iconClass = 'fa-circle-exclamation text-gold';

    toast.innerHTML = `<i class="fa-solid ${iconClass}"></i> <span>${message}</span>`;
    container.appendChild(toast);

    setTimeout(() => {
        toast.style.opacity = '0';
        toast.style.transition = 'opacity 0.3s ease';
        setTimeout(() => toast.remove(), 300);
    }, 3500);
}

// Helper: Call C++ Backend Server
async function callCppBackend(params) {
    const formData = new URLSearchParams(params);
    try {
        const response = await fetch(API_URL, {
            method: 'POST',
            headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
            body: formData.toString()
        });
        if (!response.ok) {
            throw new Error(`Server returned HTTP ${response.status}`);
        }
        return await response.json();
    } catch (e) {
        showToast(`C++ Server connection error: ${e.message}`, "danger");
        return { status: "error", message: e.message };
    }
}

// --- AUTHENTICATION (PROCESSED IN C++) ---

function switchAuthRole(role) {
    const btnPass = document.getElementById('roleTabPassenger');
    const btnDrv = document.getElementById('roleTabDriver');
    const containerPass = document.getElementById('passengerAuthContainer');
    const containerDrv = document.getElementById('driverAuthContainer');

    if (role === 'passenger') {
        btnPass?.classList.add('active');
        btnDrv?.classList.remove('active');
        containerPass?.classList.remove('hidden');
        containerDrv?.classList.add('hidden');
    } else {
        btnDrv?.classList.add('active');
        btnPass?.classList.remove('active');
        containerDrv?.classList.remove('hidden');
        containerPass?.classList.add('hidden');
    }
}

function toggleAuthMode(role, mode) {
    if (role === 'passenger') {
        document.getElementById('btnPassLoginToggle').classList.toggle('active', mode === 'login');
        document.getElementById('btnPassSignupToggle').classList.toggle('active', mode === 'signup');
        document.getElementById('formPassengerLogin').classList.toggle('hidden', mode !== 'login');
        document.getElementById('formPassengerSignup').classList.toggle('hidden', mode !== 'signup');
    } else {
        document.getElementById('btnDriverLoginToggle').classList.toggle('active', mode === 'login');
        document.getElementById('btnDriverSignupToggle').classList.toggle('active', mode === 'signup');
        document.getElementById('formDriverLogin').classList.toggle('hidden', mode !== 'login');
        document.getElementById('formDriverSignup').classList.toggle('hidden', mode !== 'signup');
    }
}

async function handlePassengerLogin(event) {
    event.preventDefault();
    const input = document.getElementById('passLoginInput').value.trim();
    const pass = document.getElementById('passLoginPassword').value;

    showToast("Authenticating via C++ Customer Model...", "info");
    const res = await callCppBackend({
        action: 'passenger_login',
        username: input,
        password: pass
    });

    if (res.status === 'success') {
        showToast(`Welcome back, ${res.user.name}!`, "success");
        logAudit('user', `Passenger ${res.user.name} (${res.user.id}) logged in via C++ Engine.`);
        loginSuccess(res.user, 'passenger');
    } else {
        showToast(res.message || "Login failed!", "danger");
    }
}

async function handlePassengerSignup(event) {
    event.preventDefault();
    const name = document.getElementById('passSignupName').value.trim();
    const phone = document.getElementById('passSignupPhone').value.trim();
    const email = document.getElementById('passSignupEmail').value.trim();
    const wallet = document.getElementById('passSignupWallet').value.trim() || '1500';
    const pass = document.getElementById('passSignupPassword').value;

    showToast("Registering in C++ and saving to customers.csv...", "info");
    const res = await callCppBackend({
        action: 'passenger_signup',
        name: name,
        phone: phone,
        email: email,
        wallet: wallet,
        password: pass
    });

    if (res.status === 'success') {
        showToast(`Registration Successful! Customer ID: ${res.user.id}`, "success");
        logAudit('user', `New Passenger ${res.user.name} registered in C++ (Wallet: ₹${res.user.wallet}).`);
        loginSuccess(res.user, 'passenger');
    } else {
        showToast(res.message || "Registration failed!", "danger");
    }
}

async function handleDriverLogin(event) {
    event.preventDefault();
    const input = document.getElementById('driverLoginInput').value.trim();
    const pass = document.getElementById('driverLoginPassword').value;

    showToast("Authenticating via C++ Driver Model...", "info");
    const res = await callCppBackend({
        action: 'driver_login',
        username: input,
        password: pass
    });

    if (res.status === 'success') {
        showToast(`Welcome on duty, Driver ${res.driver.name}!`, "success");
        logAudit('user', `Driver ${res.driver.name} logged into Driver Portal via C++.`);
        loginSuccess(res.driver, 'driver');
    } else {
        showToast(res.message || "Driver login failed!", "danger");
    }
}

async function handleDriverSignup(event) {
    event.preventDefault();
    const name = document.getElementById('driverSignupName').value.trim();
    const phone = document.getElementById('driverSignupPhone').value.trim();
    const emailEl = document.getElementById('driverSignupEmail');
    const email = (emailEl ? emailEl.value.trim() : '') || `${name.toLowerCase().replace(/\s+/g, '')}@cabs.in`;
    const license = document.getElementById('driverSignupLicense').value.trim();
    const model = document.getElementById('driverSignupModel').value.trim();
    const plate = document.getElementById('driverSignupPlate').value.trim();
    const category = document.getElementById('driverSignupCategory').value;
    const pass = document.getElementById('driverSignupPassword').value;

    showToast("Registering Driver in C++ and creating Cab via CabFactory...", "info");
    const res = await callCppBackend({
        action: 'driver_signup',
        name: name,
        phone: phone,
        email: email,
        license: license,
        model: model,
        plate: plate,
        category: category,
        password: pass
    });

    if (res.status === 'success') {
        showToast(`Driver Profile Created in C++! ID: ${res.driver.id}`, "success");
        logAudit('user', `New Driver ${res.driver.name} (${res.driver.id}) joined fleet via C++ CabFactory.`);
        loginSuccess(res.driver, 'driver');
    } else {
        showToast(res.message || "Driver registration failed!", "danger");
    }
}

function loginSuccess(userObj, role) {
    currentUser = { userObject: userObj, role: role };

    document.getElementById('authScreen').classList.add('hidden');
    document.getElementById('mainAppWrapper').classList.remove('hidden');

    document.getElementById('badgeUserName').innerText = userObj.name;
    document.getElementById('badgeUserRole').innerText = `${role === 'passenger' ? 'Passenger' : 'Driver'} (${userObj.id})`;

    if (role === 'passenger') {
        document.getElementById('badgeWalletContainer').classList.remove('hidden');
        document.getElementById('navBookRide').style.display = 'flex';
        document.getElementById('navWallet').style.display = 'flex';
        document.getElementById('navDriver').style.display = 'none';
        
        switchTab('tab-book');
        updateHeaderBadges();
        renderCustomerWalletSection();
    } else {
        document.getElementById('badgeWalletContainer').classList.add('hidden');
        document.getElementById('navBookRide').style.display = 'none';
        document.getElementById('navWallet').style.display = 'none';
        document.getElementById('navDriver').style.display = 'flex';

        switchTab('tab-driver');
        renderDriverPortal();
    }

    refreshAdminDashboard();
    startLivePortalSync();
}

function handleLogout() {
    if (liveSyncInterval) {
        clearInterval(liveSyncInterval);
        liveSyncInterval = null;
    }
    activeCustomerTrip = null;
    if (currentUser) {
        logAudit('user', `User ${currentUser.userObject.name} logged out.`);
    }
    currentUser = null;
    document.getElementById('mainAppWrapper').classList.add('hidden');
    document.getElementById('authScreen').classList.remove('hidden');
    showToast("Logged out successfully.", "info");
}

function switchTab(tabId) {
    document.querySelectorAll('.nav-btn').forEach(b => b.classList.remove('active'));
    document.querySelectorAll('.tab-content').forEach(c => c.classList.remove('active'));
    
    const targetBtn = document.querySelector(`.nav-btn[data-tab="${tabId}"]`);
    if (targetBtn) targetBtn.classList.add('active');
    
    const targetTab = document.getElementById(tabId);
    if (targetTab) targetTab.classList.add('active');

    if (tabId === 'tab-book') {
        setTimeout(() => resizeActiveMap(), 200);
    }
    if (tabId === 'tab-admin') {
        refreshAdminDashboard();
    }
}

function switchAdminTab(subTabName) {
    document.querySelectorAll('.admin-tab-btn').forEach(b => b.classList.remove('active'));
    event.currentTarget.classList.add('active');

    document.getElementById('adminSectionOverview').classList.toggle('hidden', subTabName !== 'overview');
    document.getElementById('adminSectionCustomers').classList.toggle('hidden', subTabName !== 'customers');
    document.getElementById('adminSectionDrivers').classList.toggle('hidden', subTabName !== 'drivers');
    document.getElementById('adminSectionTrips').classList.toggle('hidden', subTabName !== 'trips');
    document.getElementById('adminSectionFiles').classList.toggle('hidden', subTabName !== 'files');
}

// ============================================================================
// HYBRID UBER / APPLE CARPLAY MAP ENGINE
// • Primary: Google Maps JS + Places API (New) + Routes API v2 (Live Traffic + Alternatives)
// • Fallback: Leaflet Dark Matter + Photon Fuzzy Search + OSRM Alternatives (Zero-Key)
// ============================================================================

async function initHybridMapEngine() {
    renderHotspotChips('pune');
    try {
        const res = await fetch('/map_config.json');
        if (res.ok) {
            const cfg = await res.json();
            if (cfg && cfg.googleMapsApiKey && cfg.googleMapsApiKey !== 'YOUR_GOOGLE_MAPS_API_KEY_HERE') {
                googleMapsApiKey = cfg.googleMapsApiKey.trim();
                useGoogleMaps = true;
                loadGoogleMapsScript(googleMapsApiKey);
                return;
            }
        }
    } catch (e) {
        console.warn("map_config.json not found, using Free OpenStreetMap/Photon/OSRM fallback.");
    }
    initLeafletFallbackMap();
}

function loadGoogleMapsScript(apiKey) {
    const badge = document.getElementById('mapProviderBadge');
    if (badge) badge.innerText = 'Google Maps + Live Traffic';
    const statusEl = document.getElementById('mapStatusText');
    if (statusEl) statusEl.innerHTML = '<span class="status-dot green"></span> Google Maps Live';

    window.onGoogleMapsReady = function () {
        const city = INDIAN_CITY_DATA.pune;
        const mapEl = document.getElementById('map');
        if (!mapEl) return;

        gMap = new google.maps.Map(mapEl, {
            center: { lat: city.center[0], lng: city.center[1] },
            zoom: 12,
            styles: CARPLAY_DARK_STYLES,
            disableDefaultUI: false,
            zoomControl: true,
            mapTypeControl: false,
            streetViewControl: false,
            fullscreenControl: true
        });

        gTrafficLayer = new google.maps.TrafficLayer();
        if (trafficEnabled) {
            gTrafficLayer.setMap(gMap);
        }

        gMap.addListener('click', (e) => {
            if (activePinMode) {
                handleMapClickPin(e.latLng.lat(), e.latLng.lng(), activePinMode);
            }
        });

        updateMapMarkersOnly();
        logAudit('user', 'Google Maps JS + Places (New) + Routes API v2 connected (CarPlay Dark Mode).');
    };

    const script = document.createElement('script');
    script.src = `https://maps.googleapis.com/maps/api/js?key=${encodeURIComponent(apiKey)}&libraries=geometry,places&callback=onGoogleMapsReady`;
    script.async = true;
    script.defer = true;
    script.onerror = () => {
        console.warn("Google Maps JS failed to load, switching to Leaflet fallback.");
        useGoogleMaps = false;
        initLeafletFallbackMap();
    };
    document.head.appendChild(script);
}

function initLeafletFallbackMap() {
    useGoogleMaps = false;
    const badge = document.getElementById('mapProviderBadge');
    if (badge) badge.innerText = 'Photon Fuzzy + OSRM Free';
    const statusEl = document.getElementById('mapStatusText');
    if (statusEl) statusEl.innerHTML = '<span class="status-dot green"></span> OSM + Photon Ready';

    const city = INDIAN_CITY_DATA.pune;
    currentMap = L.map('map').setView(city.center, 12);
    currentTileLayer = L.tileLayer('https://{s}.basemaps.cartocdn.com/dark_all/{z}/{x}/{y}{r}.png', {
        attribution: '&copy; OpenStreetMap &copy; CARTO',
        maxZoom: 19
    }).addTo(currentMap);

    currentMap.on('click', (e) => {
        if (activePinMode) {
            handleMapClickPin(e.latlng.lat, e.latlng.lng, activePinMode);
        }
    });

    updateMapMarkersOnly();
}

function resizeActiveMap() {
    if (useGoogleMaps && gMap) {
        google.maps.event.trigger(gMap, 'resize');
        if (selectedPickupPlace) {
            gMap.panTo({ lat: selectedPickupPlace.coords[0], lng: selectedPickupPlace.coords[1] });
        }
    } else if (currentMap) {
        currentMap.invalidateSize();
    }
}

function changeMapVisualStyle(style) {
    if (useGoogleMaps && gMap) {
        if (style === 'dark') {
            gMap.setMapTypeId('roadmap');
            gMap.setOptions({ styles: CARPLAY_DARK_STYLES });
        } else if (style === 'roadmap') {
            gMap.setMapTypeId('roadmap');
            gMap.setOptions({ styles: [] });
        } else if (style === 'hybrid') {
            gMap.setMapTypeId('hybrid');
        }
    } else if (currentMap && currentTileLayer) {
        currentMap.removeLayer(currentTileLayer);
        let tileUrl = 'https://{s}.basemaps.cartocdn.com/dark_all/{z}/{x}/{y}{r}.png';
        if (style === 'roadmap') tileUrl = 'https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png';
        if (style === 'hybrid') tileUrl = 'https://server.arcgisonline.com/ArcGIS/rest/services/World_Imagery/MapServer/tile/{z}/{y}/{x}';
        currentTileLayer = L.tileLayer(tileUrl, { maxZoom: 19 }).addTo(currentMap);
    }
}

function toggleTrafficLayer() {
    trafficEnabled = !trafficEnabled;
    const btn = document.getElementById('btnToggleTraffic');
    if (btn) btn.classList.toggle('active', trafficEnabled);

    if (useGoogleMaps && gTrafficLayer && gMap) {
        gTrafficLayer.setMap(trafficEnabled ? gMap : null);
        showToast(trafficEnabled ? "Live Google Traffic Layer ON" : "Live Traffic Layer OFF", "info");
    } else {
        showToast("Live Traffic Layer requires Google Maps mode.", "info");
    }
}

function selectCityPill(cityKey, btnEl) {
    const cityInfo = INDIAN_CITY_DATA[cityKey];
    if (!cityInfo) return;

    const hiddenInput = document.getElementById('cityPreset');
    if (hiddenInput) hiddenInput.value = cityKey;

    document.querySelectorAll('.city-pill').forEach(p => p.classList.remove('active'));
    if (btnEl) btnEl.classList.add('active');

    renderHotspotChips(cityKey);

    if (useGoogleMaps && gMap) {
        gMap.setCenter({ lat: cityInfo.center[0], lng: cityInfo.center[1] });
        gMap.setZoom(12);
    } else if (currentMap) {
        currentMap.setView(cityInfo.center, 12);
    }
    showToast(`Search region set to ${cityInfo.name}`, "info");
}

function setupCitySelectors() {
    renderHotspotChips('pune');
}

function renderHotspotChips(cityKey) {
    const container = document.getElementById('hotspotChipsContainer');
    const cityInfo = INDIAN_CITY_DATA[cityKey] || INDIAN_CITY_DATA.pune;
    if (!container) return;

    const puneExtra = cityKey === 'pune' ? {
        "VIT Pune, Kondhwa": [18.4597, 73.8844],
        "Swargate Bus Stand": [18.5018, 73.8636],
        ...cityInfo.locations
    } : cityInfo.locations;

    const entries = Object.entries(puneExtra).slice(0, 6);
    container.innerHTML = entries.map(([name, coords]) => `
        <button type="button" class="hotspot-chip" onclick="applyQuickHotspot('${name.replace(/'/g, "\\'")}', ${coords[0]}, ${coords[1]})">
            <i class="fa-solid fa-location-dot text-cyan"></i> ${name.split(',')[0]}
        </button>
    `).join('');
}

function applyQuickHotspot(name, lat, lng) {
    const dropInput = document.getElementById('dropSearchInput');
    const pickupInput = document.getElementById('pickupSearchInput');
    if (!pickupInput.value.trim()) {
        selectedPickupPlace = { name, coords: [lat, lng] };
        pickupInput.value = name;
    } else {
        selectedDropPlace = { name, coords: [lat, lng] };
        dropInput.value = name;
    }
    updateMapMarkersOnly();
    showToast(`Selected: ${name}`, "info");
}

function clearSearchInput(target) {
    if (target === 'pickup') {
        document.getElementById('pickupSearchInput').value = '';
        selectedPickupPlace = null;
        document.getElementById('pickupAutocompleteList').classList.add('hidden');
        document.getElementById('pickupSearchInput').focus();
    } else {
        document.getElementById('dropSearchInput').value = '';
        selectedDropPlace = null;
        document.getElementById('dropAutocompleteList').classList.add('hidden');
        document.getElementById('dropSearchInput').focus();
    }
}

function swapPickupAndDrop() {
    const pIn = document.getElementById('pickupSearchInput');
    const dIn = document.getElementById('dropSearchInput');
    const tempVal = pIn.value;
    pIn.value = dIn.value;
    dIn.value = tempVal;

    const tempPlace = selectedPickupPlace;
    selectedPickupPlace = selectedDropPlace;
    selectedDropPlace = tempPlace;

    updateMapMarkersOnly();
    if (selectedPickupPlace && selectedDropPlace) {
        calculateOSRMRoute();
    }
}

function activateMapPinMode(target) {
    activePinMode = target;
    document.getElementById('mapPinBanner').classList.remove('hidden');
    document.getElementById('mapPinBannerText').innerText =
        `Click anywhere on the map to set ${target === 'pickup' ? 'PICKUP' : 'DROPOFF'} location...`;
    document.getElementById('btnPinPickup').classList.toggle('active', target === 'pickup');
    document.getElementById('btnPinDrop').classList.toggle('active', target === 'drop');
    if (useGoogleMaps && gMap) gMap.setOptions({ draggableCursor: 'crosshair' });
}

function cancelMapPinMode() {
    activePinMode = null;
    document.getElementById('mapPinBanner').classList.add('hidden');
    document.getElementById('btnPinPickup').classList.remove('active');
    document.getElementById('btnPinDrop').classList.remove('active');
    if (useGoogleMaps && gMap) gMap.setOptions({ draggableCursor: null });
}

async function handleMapClickPin(lat, lng, target) {
    cancelMapPinMode();
    let label = `Pinned (${lat.toFixed(4)}, ${lng.toFixed(4)})`;

    try {
        const revRes = await fetch(`https://nominatim.openstreetmap.org/reverse?format=json&lat=${lat}&lon=${lng}`);
        if (revRes.ok) {
            const revData = await revRes.json();
            if (revData && revData.display_name) {
                label = revData.display_name.split(',').slice(0, 3).join(', ');
            }
        }
    } catch (e) { /* keep coordinate label */ }

    if (target === 'pickup') {
        selectedPickupPlace = { name: label, coords: [lat, lng] };
        document.getElementById('pickupSearchInput').value = label;
    } else {
        selectedDropPlace = { name: label, coords: [lat, lng] };
        document.getElementById('dropSearchInput').value = label;
    }
    updateMapMarkersOnly();
    showToast(`${target === 'pickup' ? 'Pickup' : 'Dropoff'} pinned: ${label}`, "success");
}

function useCurrentGPSLocation() {
    if (!navigator.geolocation) {
        showToast("Browser GPS geolocation is unavailable.", "warning");
        return;
    }
    showToast("Detecting current GPS coordinates...", "info");
    navigator.geolocation.getCurrentPosition(
        (pos) => handleMapClickPin(pos.coords.latitude, pos.coords.longitude, 'pickup'),
        () => showToast("GPS permission denied. Type or pin your location.", "warning"),
        { timeout: 6000 }
    );
}

// --- UBER-STYLE FUZZY AUTOCOMPLETE (Google Places v1 + Photon Fallback) ---
function showPopularSuggestions(target) {
    const cityKey = document.getElementById('cityPreset')?.value || 'pune';
    const cityInfo = INDIAN_CITY_DATA[cityKey] || INDIAN_CITY_DATA.pune;

    const popularMap = cityKey === 'pune' ? {
        "VIT Pune (Kondhwa Campus)": [18.4597, 73.8844],
        "VIT Pune (Bibwewadi Campus)": [18.4636, 73.8682],
        "Swargate Bus Stand, Pune": [18.5018, 73.8636],
        "Balewadi High Street, Baner": [18.5735, 73.7798],
        ...cityInfo.locations
    } : cityInfo.locations;

    const items = Object.entries(popularMap).slice(0, 8).map(([name, coords]) => ({
        provider: 'popular',
        title: name.split(',')[0],
        subtitle: `Popular in ${cityInfo.name} • ${name}`,
        fullName: name,
        coords
    }));
    renderAutocompleteDropdown(items, target);
}

function setupAutocompleteInputs() {
    const bindInput = (inputId, listId, target) => {
        const inputEl = document.getElementById(inputId);
        const listEl = document.getElementById(listId);
        if (!inputEl || !listEl) return;

        let debounceTimer = null;

        inputEl.addEventListener('focus', () => {
            const q = inputEl.value.trim();
            if (q.length === 0) {
                showPopularSuggestions(target);
            } else {
                fetchAutocompleteSuggestions(q, target);
            }
        });

        inputEl.addEventListener('input', () => {
            if (target === 'pickup') selectedPickupPlace = null;
            else selectedDropPlace = null;

            const q = inputEl.value.trim();
            clearTimeout(debounceTimer);
            if (q.length === 0) {
                showPopularSuggestions(target);
                return;
            }
            debounceTimer = setTimeout(() => fetchAutocompleteSuggestions(q, target), 180);
        });
    };

    bindInput('pickupSearchInput', 'pickupAutocompleteList', 'pickup');
    bindInput('dropSearchInput', 'dropAutocompleteList', 'drop');

    document.addEventListener('click', (e) => {
        if (!e.target.closest('.autocomplete-wrapper')) {
            document.getElementById('pickupAutocompleteList')?.classList.add('hidden');
            document.getElementById('dropAutocompleteList')?.classList.add('hidden');
        }
    });
}

async function fetchAutocompleteSuggestions(query, target) {
    const cityKey = document.getElementById('cityPreset')?.value || 'pune';
    const cityInfo = INDIAN_CITY_DATA[cityKey] || INDIAN_CITY_DATA.pune;
    let items = [];

    if (useGoogleMaps && googleMapsApiKey) {
        try {
            const res = await fetch('https://places.googleapis.com/v1/places:autocomplete', {
                method: 'POST',
                headers: {
                    'Content-Type': 'application/json',
                    'X-Goog-Api-Key': googleMapsApiKey
                },
                body: JSON.stringify({
                    input: query,
                    locationBias: {
                        circle: {
                            center: { latitude: cityInfo.center[0], longitude: cityInfo.center[1] },
                            radius: 50000.0
                        }
                    },
                    includedRegionCodes: ["in"]
                })
            });
            if (res.ok) {
                const data = await res.json();
                items = (data.suggestions || []).slice(0, 8).map(s => {
                    const p = s.placePrediction;
                    return {
                        provider: 'google',
                        placeId: p.placeId,
                        title: p.structuredFormat?.mainText?.text || p.text?.text || '',
                        subtitle: p.structuredFormat?.secondaryText?.text || p.text?.text || '',
                        fullName: p.text?.text || ''
                    };
                });
            }
        } catch (e) {
            console.warn("Google Places Autocomplete error, falling back to Photon:", e);
        }
    }

    if (items.length < 3) {
        try {
            const url = `https://photon.komoot.io/api/?q=${encodeURIComponent(query)}&lat=${cityInfo.center[0]}&lon=${cityInfo.center[1]}&limit=8`;
            const res = await fetch(url);
            if (res.ok) {
                const data = await res.json();
                const photonItems = (data.features || []).map(f => {
                    const props = f.properties || {};
                    const coords = f.geometry?.coordinates || [cityInfo.center[1], cityInfo.center[0]];
                    const title = props.name || props.street || query;
                    const sub = [props.street, props.district, props.city || cityInfo.name, props.state].filter(Boolean).join(', ');
                    return {
                        provider: 'photon',
                        title: title,
                        subtitle: sub,
                        fullName: sub ? `${title}, ${props.city || cityInfo.name}` : title,
                        coords: [coords[1], coords[0]]
                    };
                });
                items = items.concat(photonItems).slice(0, 10);
            }
        } catch (e) {
            console.warn("Photon autocomplete error:", e);
        }
    }

    renderAutocompleteDropdown(items, target);
}

function renderAutocompleteDropdown(items, target) {
    const listId = target === 'pickup' ? 'pickupAutocompleteList' : 'dropAutocompleteList';
    const listEl = document.getElementById(listId);
    if (!listEl) return;

    if (!items || items.length === 0) {
        listEl.classList.add('hidden');
        return;
    }

    listEl.innerHTML = '';
    items.forEach(item => {
        const row = document.createElement('div');
        row.className = 'autocomplete-item';
        row.innerHTML = `
            <i class="fa-solid fa-location-dot"></i>
            <div>
                <div class="autocomplete-title">${item.title}</div>
                <div class="autocomplete-sub">${item.subtitle}</div>
            </div>
        `;
        row.addEventListener('click', () => selectAutocompleteItem(item, target));
        listEl.appendChild(row);
    });
    listEl.classList.remove('hidden');
}

async function selectAutocompleteItem(item, target) {
    const inputId = target === 'pickup' ? 'pickupSearchInput' : 'dropSearchInput';
    const listId = target === 'pickup' ? 'pickupAutocompleteList' : 'dropAutocompleteList';
    document.getElementById(listId).classList.add('hidden');
    document.getElementById(inputId).value = item.fullName || item.title;

    let coords = item.coords || null;
    let displayName = item.title;

    if (item.provider === 'google' && item.placeId) {
        try {
            const detRes = await fetch(`https://places.googleapis.com/v1/places/${encodeURIComponent(item.placeId)}`, {
                method: 'GET',
                headers: {
                    'X-Goog-Api-Key': googleMapsApiKey,
                    'X-Goog-FieldMask': 'id,displayName,formattedAddress,location'
                }
            });
            if (detRes.ok) {
                const det = await detRes.json();
                if (det.location) {
                    coords = [det.location.latitude, det.location.longitude];
                    displayName = det.displayName?.text || item.title;
                }
            }
        } catch (e) {
            console.warn("Google Place Details lookup failed:", e);
        }
    }

    if (coords) {
        const placeObj = { name: `${displayName}`, coords };
        if (target === 'pickup') selectedPickupPlace = placeObj;
        else selectedDropPlace = placeObj;
        updateMapMarkersOnly();
        if (selectedPickupPlace && selectedDropPlace) {
            calculateOSRMRoute();
        }
    }
}

async function resolveTypedAddress(text, cityInfo) {
    if (useGoogleMaps && googleMapsApiKey) {
        try {
            const autoRes = await fetch('https://places.googleapis.com/v1/places:autocomplete', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json', 'X-Goog-Api-Key': googleMapsApiKey },
                body: JSON.stringify({
                    input: text,
                    locationBias: { circle: { center: { latitude: cityInfo.center[0], longitude: cityInfo.center[1] }, radius: 40000.0 } },
                    includedRegionCodes: ["in"]
                })
            });
            if (autoRes.ok) {
                const data = await autoRes.json();
                const first = data.suggestions?.[0]?.placePrediction;
                if (first?.placeId) {
                    const detRes = await fetch(`https://places.googleapis.com/v1/places/${encodeURIComponent(first.placeId)}`, {
                        headers: { 'X-Goog-Api-Key': googleMapsApiKey, 'X-Goog-FieldMask': 'displayName,location' }
                    });
                    if (detRes.ok) {
                        const det = await detRes.json();
                        if (det.location) {
                            return { name: det.displayName?.text || text, coords: [det.location.latitude, det.location.longitude] };
                        }
                    }
                }
            }
        } catch (e) { /* fallback to Photon/Nominatim */ }
    }

    try {
        const url = `https://photon.komoot.io/api/?q=${encodeURIComponent(text + ', ' + cityInfo.name)}&lat=${cityInfo.center[0]}&lon=${cityInfo.center[1]}&limit=1`;
        const res = await fetch(url);
        if (res.ok) {
            const data = await res.json();
            if (data.features?.length > 0) {
                const f = data.features[0];
                return { name: f.properties?.name || text, coords: [f.geometry.coordinates[1], f.geometry.coordinates[0]] };
            }
        }
    } catch (e) {}
    return { name: text, coords: cityInfo.center };
}

function updateMapMarkersOnly() {
    if (useGoogleMaps && gMap) {
        if (gPickupMarker) gPickupMarker.setMap(null);
        if (gDropMarker) gDropMarker.setMap(null);

        if (selectedPickupPlace) {
            gPickupMarker = new google.maps.Marker({
                position: { lat: selectedPickupPlace.coords[0], lng: selectedPickupPlace.coords[1] },
                map: gMap,
                title: `Pickup: ${selectedPickupPlace.name}`,
                label: { text: "A", color: "#fff", fontWeight: "bold" },
                icon: { path: google.maps.SymbolPath.CIRCLE, scale: 10, fillColor: "#10b981", fillOpacity: 1, strokeColor: "#ffffff", strokeWeight: 2 }
            });
            gMap.panTo({ lat: selectedPickupPlace.coords[0], lng: selectedPickupPlace.coords[1] });
        }
        if (selectedDropPlace) {
            gDropMarker = new google.maps.Marker({
                position: { lat: selectedDropPlace.coords[0], lng: selectedDropPlace.coords[1] },
                map: gMap,
                title: `Dropoff: ${selectedDropPlace.name}`,
                label: { text: "B", color: "#fff", fontWeight: "bold" },
                icon: { path: google.maps.SymbolPath.CIRCLE, scale: 10, fillColor: "#ef4444", fillOpacity: 1, strokeColor: "#ffffff", strokeWeight: 2 }
            });
        }
    } else if (currentMap) {
        if (pickupMarker) currentMap.removeLayer(pickupMarker);
        if (dropMarker) currentMap.removeLayer(dropMarker);

        if (selectedPickupPlace) {
            pickupMarker = L.marker(selectedPickupPlace.coords).addTo(currentMap).bindPopup(`<b>Pickup:</b> ${selectedPickupPlace.name}`);
            currentMap.panTo(selectedPickupPlace.coords);
        }
        if (selectedDropPlace) {
            dropMarker = L.marker(selectedDropPlace.coords).addTo(currentMap).bindPopup(`<b>Dropoff:</b> ${selectedDropPlace.name}`);
        }
    }
}

// --- MULTI-ROUTE CALCULATION (Google Routes v2 Alternatives + OSRM Alternatives) ---
async function calculateOSRMRoute() {
    const cityKey = document.getElementById('cityPreset')?.value || 'pune';
    const cityInfo = INDIAN_CITY_DATA[cityKey] || INDIAN_CITY_DATA.pune;

    const pickupText = document.getElementById('pickupSearchInput').value.trim();
    const dropText = document.getElementById('dropSearchInput').value.trim();

    if (!pickupText || !dropText) {
        showToast("Please enter both Pickup and Dropoff locations!", "warning");
        return;
    }

    const calcBtn = document.getElementById('btnEstimateDistance');
    const originalBtnText = calcBtn.innerHTML;
    calcBtn.disabled = true;
    calcBtn.innerHTML = `<i class="fa-solid fa-spinner fa-spin"></i> Computing All Routes & Live Traffic...`;

    try {
        if (!selectedPickupPlace) selectedPickupPlace = await resolveTypedAddress(pickupText, cityInfo);
        if (!selectedDropPlace) selectedDropPlace = await resolveTypedAddress(dropText, cityInfo);

        const pCoords = selectedPickupPlace.coords;
        const dCoords = selectedDropPlace.coords;

        if (pCoords[0] === dCoords[0] && pCoords[1] === dCoords[1]) {
            showToast("Pickup and Dropoff locations must be different!", "warning");
            return;
        }

        let routes = [];
        let engineLabel = 'OSRM Multi-Route';

        if (useGoogleMaps && googleMapsApiKey) {
            try {
                const res = await fetch('https://routes.googleapis.com/directions/v2:computeRoutes', {
                    method: 'POST',
                    headers: {
                        'Content-Type': 'application/json',
                        'X-Goog-Api-Key': googleMapsApiKey,
                        'X-Goog-FieldMask': 'routes.duration,routes.distanceMeters,routes.description,routes.routeLabels,routes.polyline.encodedPolyline,routes.legs.steps.navigationInstruction,routes.legs.steps.distanceMeters'
                    },
                    body: JSON.stringify({
                        origin: { location: { latLng: { latitude: pCoords[0], longitude: pCoords[1] } } },
                        destination: { location: { latLng: { latitude: dCoords[0], longitude: dCoords[1] } } },
                        travelMode: "DRIVE",
                        routingPreference: "TRAFFIC_AWARE",
                        computeAlternativeRoutes: true,
                        languageCode: "en-US",
                        units: "METRIC"
                    })
                });
                if (res.ok) {
                    const data = await res.json();
                    if (data.routes && data.routes.length > 0) {
                        engineLabel = 'Google Routes (Traffic)';
                        routes = data.routes.map((r, idx) => {
                            const durSec = parseInt((r.duration || '0s').replace('s', ''), 10) || 60;
                            const distKm = (r.distanceMeters || 1000) / 1000.0;
                            const decoded = google.maps.geometry.encoding.decodePath(r.polyline.encodedPolyline);
                            const coords = decoded.map(pt => [pt.lat(), pt.lng()]);
                            const steps = (r.legs?.[0]?.steps || []).map(st => ({
                                text: st.navigationInstruction?.instructions || 'Continue along road',
                                dist: st.distanceMeters ? `${(st.distanceMeters / 1000).toFixed(2)} km` : ''
                            }));
                            return {
                                index: idx,
                                description: r.description || `Route ${idx + 1}`,
                                distanceKm: distKm,
                                durationMins: Math.max(1, Math.round(durSec / 60)),
                                coords,
                                steps
                            };
                        });
                    }
                }
            } catch (e) {
                console.warn("Google Routes v2 error, falling back to OSRM:", e);
            }
        }

        if (routes.length === 0) {
            const url = `https://router.project-osrm.org/route/v1/driving/${pCoords[1]},${pCoords[0]};${dCoords[1]},${dCoords[0]}?overview=full&geometries=geojson&alternatives=3&steps=true`;
            const res = await fetch(url);
            const data = await res.json();
            if (data.code === 'Ok' && data.routes.length > 0) {
                routes = data.routes.map((r, idx) => {
                    const coords = r.geometry.coordinates.map(c => [c[1], c[0]]);
                    const steps = (r.legs?.[0]?.steps || []).slice(0, 20).map(st => ({
                        text: `${st.maneuver?.type || 'Go'} ${st.name ? 'onto ' + st.name : ''}`.trim(),
                        dist: `${(st.distance / 1000).toFixed(2)} km`
                    }));
                    return {
                        index: idx,
                        description: r.legs?.[0]?.summary || `Route Option ${idx + 1}`,
                        distanceKm: r.distance / 1000.0,
                        durationMins: Math.max(1, Math.round(r.duration / 60)),
                        coords,
                        steps
                    };
                });
            }
        }

        if (routes.length === 0) {
            const dist = haversineDistance(pCoords, dCoords);
            routes = [{
                index: 0,
                description: 'Direct Route',
                distanceKm: dist,
                durationMins: Math.max(2, Math.round(dist * 2.2)),
                coords: [pCoords, dCoords],
                steps: [{ text: `Direct travel from ${selectedPickupPlace.name} to ${selectedDropPlace.name}`, dist: `${dist.toFixed(1)} km` }]
            }];
            engineLabel = 'Haversine Fallback';
        }

        // Tag Shortest, Fastest, and Longest/Alternate paths
        const minDist = Math.min(...routes.map(r => r.distanceKm));
        const maxDist = Math.max(...routes.map(r => r.distanceKm));
        const minDur = Math.min(...routes.map(r => r.durationMins));

        routes.forEach(r => {
            r.tags = [];
            if (Math.abs(r.durationMins - minDur) < 0.01) r.tags.push({ cls: 'fastest', label: '⚡ FASTEST' });
            if (Math.abs(r.distanceKm - minDist) < 0.05) r.tags.push({ cls: 'shortest', label: '📏 SHORTEST' });
            if (routes.length > 1 && Math.abs(r.distanceKm - maxDist) < 0.05 && maxDist > minDist + 0.2) {
                r.tags.push({ cls: 'longest', label: '🛣️ LONGER ALT' });
            }
        });

        computedRoutesList = routes;
        window.activeRouteLocations = { pickup: selectedPickupPlace.name, drop: selectedDropPlace.name };
        document.getElementById('routingEngineValue').innerText = engineLabel;
        document.getElementById('routeAlternativesContainer').classList.remove('hidden');

        await selectRouteOption(0);
        showToast(`Found ${routes.length} route${routes.length > 1 ? 's' : ''}! Click any route to compare fares.`, "success");
    } finally {
        calcBtn.disabled = false;
        calcBtn.innerHTML = originalBtnText;
    }
}

async function selectRouteOption(idx) {
    if (!computedRoutesList || !computedRoutesList[idx]) return;
    selectedRouteIndex = idx;
    const activeRoute = computedRoutesList[idx];

    currentEstimatedDistanceKm = activeRoute.distanceKm.toFixed(1);
    document.getElementById('distValue').innerText = `${currentEstimatedDistanceKm} km`;
    document.getElementById('durationValue').innerText = `${activeRoute.durationMins} mins`;
    document.getElementById('distanceBanner').classList.remove('hidden');
    window.activeRouteCoords = activeRoute.coords;

    renderRouteAlternativeCards();
    renderTurnByTurnSteps(activeRoute.steps);
    drawAllRoutesOnMap(idx);
    await updateFareCardsFromCpp(currentEstimatedDistanceKm);
    document.getElementById('btnConfirmBooking').disabled = false;
}

function renderRouteAlternativeCards() {
    const listEl = document.getElementById('routeAlternativesList');
    if (!listEl) return;

    listEl.innerHTML = computedRoutesList.map((r, i) => `
        <div class="route-option-card ${i === selectedRouteIndex ? 'active' : ''}" onclick="selectRouteOption(${i})">
            <div class="route-option-meta">
                <div class="route-via">via ${r.description}</div>
                <div class="route-badges">
                    ${r.tags.map(t => `<span class="route-tag ${t.cls}">${t.label}</span>`).join('')}
                </div>
            </div>
            <div class="route-option-stats">
                <strong>${r.distanceKm.toFixed(1)} km</strong>
                <span>${r.durationMins} mins</span>
            </div>
        </div>
    `).join('');
}

function renderTurnByTurnSteps(steps) {
    const drawer = document.getElementById('turnByTurnDrawer');
    if (!drawer) return;
    if (!steps || steps.length === 0) {
        drawer.innerHTML = '<div class="dir-step"><span>Follow highlighted route to destination</span></div>';
        return;
    }
    drawer.innerHTML = steps.map((s, i) => `
        <div class="dir-step">
            <span><strong>${i + 1}.</strong> ${s.text}</span>
            <span class="text-cyan">${s.dist}</span>
        </div>
    `).join('');
}

function toggleTurnByTurnDrawer() {
    document.getElementById('turnByTurnDrawer')?.classList.toggle('hidden');
}

function drawAllRoutesOnMap(activeIdx) {
    updateMapMarkersOnly();

    if (useGoogleMaps && gMap) {
        gRoutePolylines.forEach(p => p.setMap(null));
        gRoutePolylines = [];
        const bounds = new google.maps.LatLngBounds();

        computedRoutesList.forEach((r, idx) => {
            const isSelected = idx === activeIdx;
            const path = r.coords.map(c => ({ lat: c[0], lng: c[1] }));
            path.forEach(pt => bounds.extend(pt));

            const poly = new google.maps.Polyline({
                path,
                geodesic: true,
                strokeColor: isSelected ? '#3b82f6' : '#64748b',
                strokeOpacity: isSelected ? 0.95 : 0.55,
                strokeWeight: isSelected ? 6 : 4,
                zIndex: isSelected ? 20 : 5,
                map: gMap
            });
            poly.addListener('click', () => selectRouteOption(idx));
            gRoutePolylines.push(poly);
        });
        gMap.fitBounds(bounds, { top: 50, right: 50, bottom: 50, left: 50 });
    } else if (currentMap) {
        if (routePolyline) currentMap.removeLayer(routePolyline);
        lAltPolylines.forEach(p => currentMap.removeLayer(p));
        lAltPolylines = [];

        computedRoutesList.forEach((r, idx) => {
            const isSelected = idx === activeIdx;
            const poly = L.polyline(r.coords, {
                color: isSelected ? '#3b82f6' : '#64748b',
                weight: isSelected ? 6 : 4,
                opacity: isSelected ? 0.9 : 0.55,
                dashArray: isSelected ? null : '6, 8'
            }).addTo(currentMap);
            poly.on('click', () => selectRouteOption(idx));
            if (isSelected) routePolyline = poly;
            else lAltPolylines.push(poly);
        });
        if (routePolyline) currentMap.fitBounds(routePolyline.getBounds(), { padding: [50, 50] });
    }
}

function haversineDistance(coords1, coords2) {
    const R = 6371;
    const dLat = (coords2[0] - coords1[0]) * Math.PI / 180;
    const dLon = (coords2[1] - coords1[1]) * Math.PI / 180;
    const a = Math.sin(dLat / 2) * Math.sin(dLat / 2) +
              Math.cos(coords1[0] * Math.PI / 180) * Math.cos(coords2[0] * Math.PI / 180) *
              Math.sin(dLon / 2) * Math.sin(dLon / 2);
    return R * 2 * Math.atan2(Math.sqrt(a), Math.sqrt(1 - a));
}

// 100% C++ Polymorphic Fare Calculation + Strategy Surge (SOLID: Open/Closed Principle)
async function updateFareCardsFromCpp(distKm) {
    const carpoolEl = document.getElementById('toggleCarpoolRide');
    const isCarpool = carpoolEl ? carpoolEl.checked : false;

    const res = await callCppBackend({
        action: 'estimate_fares',
        distance: distKm.toString(),
        is_carpool: isCarpool ? 'true' : 'false'
    });

    if (res.status === 'success' && res.fares) {
        lastFaresMap = res.fares;
        document.getElementById('priceMini').innerText = `₹${res.fares.mini.toFixed(2)}`;
        document.getElementById('priceSedan').innerText = `₹${res.fares.sedan.toFixed(2)}`;
        document.getElementById('priceSUV').innerText = `₹${res.fares.suv.toFixed(2)}`;
        const evEl = document.getElementById('priceEV');
        if (evEl && res.fares.ev !== undefined) {
            evEl.innerText = `₹${res.fares.ev.toFixed(2)}`;
        }

        const badge = document.getElementById('surgeStatusBadge');
        if (badge && res.surgeMultiplier !== undefined) {
            badge.innerHTML = `<i class="fa-solid fa-bolt"></i> ${res.surgeMultiplier.toFixed(2)}x ${res.surgeStrategy || 'Standard'}`;
        }
        updateEcoAndSplitBanner(distKm);
    }
}

function updateEcoAndSplitBanner(distKm) {
    const banner = document.getElementById('ecoSplitBanner');
    if (!banner || !lastFaresMap) return;

    const carpool = document.getElementById('toggleCarpoolRide')?.checked;
    const fare = lastFaresMap[selectedCabType] || lastFaresMap.sedan || 0;
    const d = parseFloat(distKm) || 0;

    let co2Saved = 0;
    if (selectedCabType === 'ev') co2Saved += d * 0.14;
    if (carpool) co2Saved += d * 0.08;

    document.getElementById('ecoCo2Saved').innerText = co2Saved > 0 ? `${co2Saved.toFixed(2)} kg (Eco)` : '0.0 kg (Switch to EV/Carpool)';
    document.getElementById('splitFareValue').innerText = `₹${(fare / 2).toFixed(2)}/person`;
    banner.classList.remove('hidden');
}

function onCarpoolToggleChange() {
    if (currentEstimatedDistanceKm > 0) {
        updateFareCardsFromCpp(currentEstimatedDistanceKm);
    }
}

function animateTaxiAlongRoute(coords, onComplete) {
    if (!coords || coords.length === 0) {
        if (onComplete) onComplete();
        return;
    }

    let step = 0;
    const totalSteps = coords.length;

    if (useGoogleMaps && gMap) {
        if (gTaxiMarker) gTaxiMarker.setMap(null);
        gTaxiMarker = new google.maps.Marker({
            position: { lat: coords[0][0], lng: coords[0][1] },
            map: gMap,
            icon: {
                path: google.maps.SymbolPath.FORWARD_CLOSED_ARROW,
                scale: 6,
                fillColor: "#f59e0b",
                fillOpacity: 1,
                strokeColor: "#ffffff",
                strokeWeight: 2
            },
            zIndex: 99
        });
        const interval = setInterval(() => {
            if (step < totalSteps) {
                gTaxiMarker.setPosition({ lat: coords[step][0], lng: coords[step][1] });
                step++;
            } else {
                clearInterval(interval);
                if (onComplete) onComplete();
            }
        }, Math.max(20, 2000 / totalSteps));
    } else if (currentMap) {
        if (taxiAnimatedMarker) currentMap.removeLayer(taxiAnimatedMarker);
        taxiAnimatedMarker = L.marker(coords[0], { icon: taxiIcon }).addTo(currentMap);
        const interval = setInterval(() => {
            if (step < totalSteps) {
                taxiAnimatedMarker.setLatLng(coords[step]);
                step++;
            } else {
                clearInterval(interval);
                if (onComplete) onComplete();
            }
        }, Math.max(20, 2000 / totalSteps));
    }
}

// --- BOOK RIDE (EXECUTED IN C++ BOOKINGMANAGER) ---
async function processBooking() {
    if (!currentUser || currentUser.role !== 'passenger') {
        showToast("Please login as a passenger to book a ride!", "warning");
        return;
    }

    const cust = currentUser.userObject;
    const locs = window.activeRouteLocations || { pickup: "Pune City", drop: "Pune Station" };
    const dist = parseFloat(currentEstimatedDistanceKm);

    const btn = document.getElementById('btnConfirmBooking');
    btn.disabled = true;
    btn.innerHTML = `<i class="fa-solid fa-spinner fa-spin"></i> Dispatching via C++ Engine...`;

    const carpoolEl = document.getElementById('toggleCarpoolRide');
    const isCarpool = carpoolEl ? carpoolEl.checked : false;

    const res = await callCppBackend({
        action: 'book_ride',
        customer_id: cust.id,
        cab_type: selectedCabType,
        pickup: locs.pickup,
        dropoff: locs.drop,
        distance: dist.toString(),
        is_carpool: isCarpool ? 'true' : 'false',
        auto_complete: 'false'
    });

    btn.disabled = false;
    btn.innerHTML = `<i class="fa-solid fa-bolt"></i> Confirm & Dispatch Driver`;

    if (res.status !== 'success') {
        showToast(res.message || "Ride booking failed in C++ backend!", "danger");
        return;
    }

    const trip = res.trip;
    cust.wallet = trip.updatedWallet;
    activeCustomerTrip = trip;

    logAudit('ride', `Trip ${trip.tripId} dispatched to ${trip.driverName} (${trip.cabPlate}) • OTP: ${trip.otpPin}`);
    showToast(`Driver ${trip.driverName} dispatched! Share OTP ${trip.otpPin} to start ride.`, "success");

    updateHeaderBadges();
    renderCustomerLiveRideTracker(trip);
    renderCustomerWalletSection();
    refreshAdminDashboard();
}

function renderCustomerLiveRideTracker(trip) {
    const card = document.getElementById('liveRideTrackerCard');
    if (!card) return;
    if (!trip || trip.tripStatus === 2 || trip.tripStatus === 3) {
        card.classList.add('hidden');
        return;
    }

    card.classList.remove('hidden');
    document.getElementById('trackerOtpPin').innerText = trip.otpPin || '----';
    document.getElementById('trackerRouteTitle').innerText = `${trip.pickup} ➔ ${trip.dropoff}`;
    document.getElementById('trackerDriverName').innerText = `${trip.driverName} (${trip.driverRating || 5.0}★) • ${trip.driverPhone || ''}`;
    document.getElementById('trackerDriverMeta').innerText = `${trip.cabModel || trip.cabType} [${trip.cabPlate}] • At: ${trip.driverLocation || 'En Route'}`;

    const badge = document.getElementById('trackerStatusBadge');
    const s1 = document.getElementById('tStep1');
    const s2 = document.getElementById('tStep2');
    const s3 = document.getElementById('tStep3');
    const s4 = document.getElementById('tStep4');
    [s1, s2, s3, s4].forEach(el => { el.classList.remove('active', 'done'); });

    const st = trip.tripStatus;
    if (st === 5) { // DRIVER_ASSIGNED
        badge.innerHTML = '<i class="fa-solid fa-satellite-dish fa-beat"></i> Driver Dispatched';
        s1.classList.add('active');
    } else if (st === 6) { // DRIVER_ARRIVING
        badge.innerHTML = '<i class="fa-solid fa-location-crosshairs fa-beat"></i> Driver Arrived at Pickup!';
        s1.classList.add('done'); s2.classList.add('active');
    } else if (st === 1) { // IN_PROGRESS
        badge.innerHTML = '<i class="fa-solid fa-route fa-beat"></i> OTP Verified • Ride In Transit';
        s1.classList.add('done'); s2.classList.add('done'); s3.classList.add('active');
    }
}

async function simulateSingleTabCompletion() {
    if (!activeCustomerTrip) return;
    const tid = activeCustomerTrip.tripId;
    const otp = activeCustomerTrip.otpPin;

    if (activeCustomerTrip.tripStatus !== 1) {
        await callCppBackend({ action: 'advance_ride_state', trip_id: tid, next_status: '1', otp_pin: String(otp) });
    }
    animateTaxiAlongRoute(window.activeRouteCoords || [], async () => {
        const res = await callCppBackend({ action: 'advance_ride_state', trip_id: tid, next_status: '2' });
        if (res.status === 'success') {
            await syncCustomerLiveState();
        }
    });
}

async function cancelActiveCustomerRide() {
    if (!activeCustomerTrip) return;
    await cancelTripFromHistory(activeCustomerTrip.tripId);
    activeCustomerTrip = null;
    document.getElementById('liveRideTrackerCard')?.classList.add('hidden');
}

function showReceiptModal(trip) {
    const modal = document.getElementById('receiptModal');
    const body = document.getElementById('receiptBody');
    lastCompletedReceiptTripId = trip.tripId;

    document.querySelectorAll('.star-btn').forEach(b => b.classList.remove('selected'));

    body.innerHTML = `
        <div class="receipt-row"><span>Trip ID:</span> <strong>${trip.tripId}</strong></div>
        <div class="receipt-row"><span>Security OTP PIN:</span> <strong class="text-gold">${trip.otpPin || '1024'}</strong></div>
        <div class="receipt-row"><span>Security Pass Token:</span> <span style="font-family: monospace; font-size: 0.8rem;">${trip.securityToken || 'OTP-VERIFIED'}</span></div>
        <div class="receipt-row"><span>Date & Time:</span> <span>${trip.timestamp}</span></div>
        <div class="receipt-row"><span>Customer:</span> <span>${trip.customerName} (${trip.customerId})</span></div>
        <div class="receipt-row"><span>Driver Assigned:</span> <span>${trip.driverName} (${trip.driverId})</span></div>
        <div class="receipt-row"><span>Vehicle Plate:</span> <span>${trip.cabPlate} [${trip.cabType}]</span></div>
        <div class="receipt-row"><span>Pickup:</span> <span>${trip.pickup}</span></div>
        <div class="receipt-row"><span>Dropoff:</span> <span>${trip.dropoff || trip.drop}</span></div>
        <div class="receipt-row"><span>Distance & Surge:</span> <span>${trip.distance} km (${(trip.surgeMultiplier || 1.0).toFixed(2)}x${trip.isCarpool ? ' Carpool' : ''})</span></div>
        <div class="receipt-row total"><span>Total Amount Paid:</span> <span>₹${trip.fare.toFixed(2)}</span></div>
    `;

    modal.classList.remove('hidden');
}

async function submitDriverRating(stars) {
    if (!lastCompletedReceiptTripId) return;
    const buttons = document.querySelectorAll('.star-btn');
    buttons.forEach((b, idx) => b.classList.toggle('selected', idx < stars));

    const res = await callCppBackend({
        action: 'rate_driver',
        trip_id: lastCompletedReceiptTripId,
        rating: String(stars)
    });
    if (res.status === 'success') {
        showToast(`Rated Driver ${stars}★! Updated C++ Driver Rating: ${res.newDriverRating}★`, "success");
        refreshAdminDashboard();
    }
}

function startLivePortalSync() {
    if (liveSyncInterval) clearInterval(liveSyncInterval);
    if (currentUser?.role === 'passenger') syncCustomerLiveState();
    if (currentUser?.role === 'driver') syncDriverLiveDispatch();

    liveSyncInterval = setInterval(() => {
        if (!currentUser) return;
        if (currentUser.role === 'passenger') syncCustomerLiveState();
        else if (currentUser.role === 'driver') syncDriverLiveDispatch();
    }, 2500);
}

async function syncCustomerLiveState() {
    if (!currentUser || currentUser.role !== 'passenger') return;
    const cust = currentUser.userObject;
    const targetTripId = activeCustomerTrip ? activeCustomerTrip.tripId : '';

    const res = await callCppBackend({
        action: 'sync_customer_ride',
        customer_id: cust.id,
        trip_id: targetTripId
    });
    if (res.status !== 'success') return;

    if (res.wallet !== undefined && res.wallet !== cust.wallet) {
        cust.wallet = res.wallet;
        updateHeaderBadges();
    }

    if (!res.hasTrip || !res.trip) {
        activeCustomerTrip = null;
        document.getElementById('liveRideTrackerCard')?.classList.add('hidden');
        return;
    }

    const prevStatus = activeCustomerTrip ? activeCustomerTrip.tripStatus : null;
    const trip = res.trip;

    if (trip.tripStatus === 2) { // COMPLETED by Driver!
        document.getElementById('liveRideTrackerCard')?.classList.add('hidden');
        if (activeCustomerTrip && activeCustomerTrip.tripId === trip.tripId && prevStatus !== 2) {
            showToast(`Ride ${trip.tripId} completed by ${trip.driverName}!`, "success");
            showReceiptModal(trip);
            renderCustomerWalletSection();
            refreshAdminDashboard();
        }
        activeCustomerTrip = null;
        return;
    }

    if (trip.tripStatus === 3) { // CANCELLED
        activeCustomerTrip = null;
        document.getElementById('liveRideTrackerCard')?.classList.add('hidden');
        return;
    }

    activeCustomerTrip = trip;
    renderCustomerLiveRideTracker(trip);

    if (prevStatus !== null && prevStatus !== trip.tripStatus) {
        if (trip.tripStatus === 6) showToast(`Driver ${trip.driverName} has arrived at pickup! Share OTP ${trip.otpPin}.`, "info");
        if (trip.tripStatus === 1) {
            showToast("OTP Verified! Your ride is now In Transit.", "success");
            animateTaxiAlongRoute(window.activeRouteCoords || [], null);
        }
    }
}

function updateHeaderBadges() {
    if (!currentUser) return;
    const user = currentUser.userObject;
    document.getElementById('badgeUserName').innerText = user.name;
    const balance = user.wallet !== undefined ? user.wallet : 0;
    document.getElementById('badgeWalletBalance').innerText = `₹${balance.toFixed(2)}`;
    document.getElementById('walletCurrentAmount').innerText = `₹${balance.toFixed(2)}`;
}

// --- WALLET LEDGER & DEPOSIT (100% C++ HANDLED) ---
async function renderCustomerWalletSection() {
    if (!currentUser || currentUser.role !== 'passenger') return;
    const cust = currentUser.userObject;

    const adminData = await callCppBackend({ action: 'get_all_data' });
    let myTrips = [];
    if (adminData.status === 'success' && adminData.trips) {
        myTrips = adminData.trips.filter(t => t.customerId === cust.id);
    }

    const totalSpent = myTrips.reduce((sum, t) => sum + t.fare, 0);
    const avgSpent = myTrips.length > 0 ? (totalSpent / myTrips.length) : 0;

    document.getElementById('walletStatRides').innerText = `${myTrips.length} Rides`;
    document.getElementById('walletStatSpending').innerText = `₹${totalSpent.toFixed(2)}`;
    document.getElementById('walletStatDeposits').innerText = `₹${((cust.wallet || 0) + totalSpent).toFixed(2)}`;
    document.getElementById('walletStatAvgSpent').innerText = `₹${avgSpent.toFixed(2)}`;

    const container = document.getElementById('customerTripHistory');
    if (myTrips.length === 0) {
        container.innerHTML = `<p style="color: var(--text-muted); text-align: center; padding: 1rem;">No ride transactions recorded in C++ CSV yet.</p>`;
        return;
    }

    container.innerHTML = myTrips.map(t => `
        <div class="history-item">
            <div style="display: flex; align-items: center; gap: 1rem;">
                <div class="history-icon ride">
                    <i class="fa-solid fa-taxi"></i>
                </div>
                <div>
                    <h4 style="font-size: 0.9rem; font-weight: 600;">Trip ${t.tripId} (${t.pickup} ➔ ${t.drop})</h4>
                    <span style="font-size: 0.75rem; color: var(--text-muted);">${t.timestamp} • ${t.driverName} • ${t.status === 3 ? '<strong class="text-red">Cancelled</strong>' : '<strong class="text-green">Completed</strong>'}</span>
                </div>
            </div>
            <div style="text-align: right; display:flex; align-items:center; gap:0.75rem;">
                <span style="font-size: 1rem; font-weight: 700; color: ${t.status === 3 ? 'var(--text-muted)' : 'var(--danger-red)'};">
                    ${t.status === 3 ? 'Refunded' : `- ₹${t.fare.toFixed(2)}`}
                </span>
                <button onclick="openFormalCppReceipt('${t.tripId}', false)" class="btn btn-sm btn-primary" style="padding: 0.25rem 0.55rem; font-size: 0.72rem;" title="Generate C++ GST Tax Invoice"><i class="fa-solid fa-file-invoice"></i> Receipt</button>
                ${t.status !== 3 ? `<button onclick="cancelTripFromHistory('${t.tripId}')" class="btn btn-sm btn-danger" style="padding: 0.25rem 0.55rem; font-size: 0.72rem;"><i class="fa-solid fa-ban"></i> Cancel</button>` : ''}
            </div>
        </div>
    `).join('');
}

async function cancelTripFromHistory(tripId) {
    const res = await callCppBackend({ action: 'cancel_ride', trip_id: tripId });
    if (res.status === 'success') {
        if (currentUser && currentUser.role === 'passenger') {
            currentUser.userObject.wallet += res.refundAmount;
            updateHeaderBadges();
        }
        logAudit('ride', `Trip ${tripId} cancelled via State Machine. Refunded ₹${res.refundAmount.toFixed(2)} via operator+`);
        showToast(`Trip ${tripId} cancelled! 90% refund (₹${res.refundAmount.toFixed(2)}) credited.`, "success");
        renderCustomerWalletSection();
        refreshAdminDashboard();
    } else {
        showToast(res.message || "Cancellation failed.", "danger");
    }
}

async function triggerDriverSOSAlert() {
    if (!currentUser || currentUser.role !== 'driver') return;
    const drv = currentUser.userObject;
    const res = await callCppBackend({
        action: 'trigger_sos',
        driver_id: drv.id,
        reason: 'Driver Web Portal Emergency SOS Beacon'
    });
    if (res.status === 'success') {
        drv.isAvailable = false;
        renderDriverPortal();
        logAudit('driver', `EMERGENCY SOS triggered by ${drv.name} (${drv.id}) via ITelemetryBeacon!`);
        showToast(res.message, "danger");
        refreshAdminDashboard();
    } else {
        showToast(res.message || "SOS trigger failed.", "danger");
    }
}

async function changeSurgeStrategy(mode) {
    const res = await callCppBackend({ action: 'set_surge_mode', mode: mode });
    if (res.status === 'success') {
        logAudit('user', `Surge Pricing Strategy switched to: ${res.strategy} (${res.multiplier.toFixed(2)}x)`);
        showToast(`Pricing Strategy: ${res.strategy} (${res.multiplier.toFixed(2)}x)`, "info");
        if (currentEstimatedDistanceKm > 0) updateFareCardsFromCpp(currentEstimatedDistanceKm);
        refreshOOPTelemetry();
    }
}

async function refreshOOPTelemetry() {
    const res = await callCppBackend({ action: 'get_oop_telemetry' });
    if (res.status !== 'success') return;

    const sc = res.staticCounters;
    const tmpl = res.templates;
    const bin = res.binaryLedger;

    const elStatic = document.getElementById('oopStaticCounters');
    if (elStatic && sc) elStatic.innerText = `Users: ${sc.totalUsers} | Cabs: ${sc.totalCabs} | OTPs: ${sc.totalPasses}`;

    const elTmpl = document.getElementById('oopTemplateRatings');
    if (elTmpl && tmpl) elTmpl.innerText = `Cust: ${tmpl.avgCustomerRating.toFixed(2)}★ | Drv: ${tmpl.avgDriverRating.toFixed(2)}★`;

    const elBin = document.getElementById('oopBinaryLedgerStats');
    if (elBin && bin) elBin.innerText = `${bin.fileSizeBytes} bytes (${bin.totalRecords} records)`;

    refreshFleetAnalytics();
}

// --- DEDICATED DRIVER PORTAL (100% C++ HANDLED & LIVE SYNCED) ---
function renderDriverPortal() {
    if (!currentUser || currentUser.role !== 'driver') return;
    const drv = currentUser.userObject;

    document.getElementById('driverActiveName').innerText = `${drv.name} (${drv.rating || 5.0}★)`;
    document.getElementById('driverActiveLicense').innerText = drv.license;
    document.getElementById('driverActiveCab').innerText = `${drv.cabId} (${drv.cabModel || 'Car'} [${drv.cabPlate || 'Standard'}])`;
    document.getElementById('driverActiveEarnings').innerText = `₹${drv.earnings.toFixed(2)}`;

    const btnStatus = document.getElementById('btnToggleDriverStatus');
    if (drv.isAvailable) {
        btnStatus.className = 'btn btn-sm btn-success';
        btnStatus.innerHTML = '<i class="fa-solid fa-circle"></i> Available';
    } else {
        btnStatus.className = 'btn btn-sm btn-danger';
        btnStatus.innerHTML = '<i class="fa-solid fa-circle"></i> On Trip / Offline';
    }

    syncDriverLiveDispatch();
    refreshDriverRosterCards();
}

async function syncDriverLiveDispatch() {
    if (!currentUser || currentUser.role !== 'driver') return;
    const drv = currentUser.userObject;

    const res = await callCppBackend({
        action: 'sync_driver_dispatch',
        driver_id: drv.id
    });
    if (res.status !== 'success') return;

    if (res.driver) {
        drv.isAvailable = res.driver.isAvailable;
        drv.earnings = res.driver.earnings;
        drv.rating = res.driver.rating;
        drv.location = res.driver.location;
        document.getElementById('driverActiveName').innerText = `${drv.name} (${drv.rating.toFixed(1)}★)`;
        document.getElementById('driverActiveEarnings').innerText = `₹${drv.earnings.toFixed(2)}`;

        const btnStatus = document.getElementById('btnToggleDriverStatus');
        if (drv.isAvailable) {
            btnStatus.className = 'btn btn-sm btn-success';
            btnStatus.innerHTML = '<i class="fa-solid fa-circle"></i> Available';
        } else {
            btnStatus.className = 'btn btn-sm btn-danger';
            btnStatus.innerHTML = '<i class="fa-solid fa-circle"></i> On Trip / Offline';
        }
    }

    const box = document.getElementById('driverActiveDispatchContainer');
    if (!box) return;

    if (!res.hasActiveTrip || !res.activeTrip) {
        box.innerHTML = `<p style="color: var(--text-muted);">No active ride dispatch assigned right now. Current Location: <strong class="text-cyan">${drv.location}</strong></p>`;
        return;
    }

    const t = res.activeTrip;
    const existingOtpEl = document.getElementById('driverOtpInput');
    const typedOtpVal = existingOtpEl ? existingOtpEl.value : '';

    let controlsHtml = '';
    if (t.tripStatus === 5) { // DRIVER_ASSIGNED
        controlsHtml = `
            <button type="button" onclick="driverNotifyArrived('${t.tripId}')" class="btn btn-sm btn-primary">
                <i class="fa-solid fa-location-crosshairs"></i> I've Arrived at Pickup
            </button>
            <div style="display:flex; gap:0.4rem; align-items:center;">
                <input type="text" id="driverOtpInput" class="custom-input" style="width:110px; padding:0.35rem 0.6rem;" placeholder="4-Digit OTP" value="${typedOtpVal}">
                <button type="button" onclick="driverVerifyOtpAndStart('${t.tripId}')" class="btn btn-sm btn-success">
                    <i class="fa-solid fa-key"></i> Verify & Start
                </button>
            </div>
        `;
    } else if (t.tripStatus === 6) { // DRIVER_ARRIVING
        controlsHtml = `
            <div style="display:flex; gap:0.4rem; align-items:center;">
                <input type="text" id="driverOtpInput" class="custom-input" style="width:120px; padding:0.35rem 0.6rem;" placeholder="Enter OTP" value="${typedOtpVal}">
                <button type="button" onclick="driverVerifyOtpAndStart('${t.tripId}')" class="btn btn-sm btn-success">
                    <i class="fa-solid fa-play"></i> Verify OTP & Start Ride
                </button>
            </div>
        `;
    } else if (t.tripStatus === 1) { // IN_PROGRESS
        controlsHtml = `
            <button type="button" onclick="driverCompleteRide('${t.tripId}')" class="btn btn-success btn-block">
                <i class="fa-solid fa-flag-checkered"></i> Complete Ride & Credit ₹${(t.fare * 0.85).toFixed(2)}
            </button>
        `;
    }

    box.innerHTML = `
        <div style="width:100%;">
            <div style="display:flex; justify-content:space-between; align-items:center; margin-bottom:0.5rem;">
                <span class="pill-badge green">${t.tripStatusText}</span>
                <strong class="text-gold">${t.tripId} • ₹${t.fare.toFixed(2)}</strong>
            </div>
            <p style="font-size:0.88rem; margin-bottom:0.25rem;"><strong>Passenger:</strong> ${t.customerName} (${t.customerPhone})</p>
            <p style="font-size:0.82rem; color:var(--text-muted); margin-bottom:0.75rem;">${t.pickup} ➔ ${t.dropoff} (${t.distance} km${t.isCarpool ? ' • Carpool' : ''})</p>
            <div style="display:flex; flex-wrap:wrap; gap:0.5rem; align-items:center;">
                ${controlsHtml}
            </div>
        </div>
    `;
}

async function driverNotifyArrived(tripId) {
    const res = await callCppBackend({ action: 'advance_ride_state', trip_id: tripId, next_status: '6' });
    if (res.status === 'success') {
        showToast("Passenger notified that you have arrived!", "info");
        syncDriverLiveDispatch();
    } else showToast(res.message || "Update failed", "danger");
}

async function driverVerifyOtpAndStart(tripId) {
    const otp = document.getElementById('driverOtpInput')?.value.trim();
    if (!otp) {
        showToast("Ask passenger for their 4-digit Boarding OTP!", "warning");
        return;
    }
    const res = await callCppBackend({ action: 'advance_ride_state', trip_id: tripId, next_status: '1', otp_pin: otp });
    if (res.status === 'success') {
        showToast("OTP Verified in C++! Ride is now In Progress.", "success");
        syncDriverLiveDispatch();
    } else {
        showToast(res.message || "Invalid OTP!", "danger");
    }
}

async function driverCompleteRide(tripId) {
    const res = await callCppBackend({ action: 'advance_ride_state', trip_id: tripId, next_status: '2' });
    if (res.status === 'success') {
        showToast(`Ride ${tripId} completed! Earnings credited in C++.`, "success");
        syncDriverLiveDispatch();
        refreshAdminDashboard();
    } else {
        showToast(res.message || "Failed to complete ride.", "danger");
    }
}

async function updateDriverLocation() {
    if (!currentUser || currentUser.role !== 'driver') return;
    const drv = currentUser.userObject;
    const newLoc = document.getElementById('inputDriverNewLocation')?.value.trim();
    if (!newLoc) {
        showToast("Please enter your current location landmark!", "warning");
        return;
    }
    const res = await callCppBackend({
        action: 'update_driver_location',
        driver_id: drv.id,
        location: newLoc
    });
    if (res.status === 'success') {
        drv.location = newLoc;
        showToast(`GPS Location updated to: ${newLoc}`, "success");
        document.getElementById('inputDriverNewLocation').value = '';
        syncDriverLiveDispatch();
        refreshDriverRosterCards();
        refreshAdminDashboard();
    } else {
        showToast(res.message || "Location update failed.", "danger");
    }
}

async function refreshDriverRosterCards() {
    const grid = document.getElementById('driverCardsGrid');
    if (!grid) return;
    const res = await callCppBackend({ action: 'get_all_data' });
    if (res.status !== 'success' || !res.drivers) return;

    grid.innerHTML = res.drivers.map(d => `
        <div class="driver-card">
            <div class="driver-card-header">
                <div>
                    <strong>${d.name}</strong> ${d.id === 'DRV401' ? '<span class="pill-badge" style="background:rgba(168,85,247,0.2);color:#c084fc;font-size:0.65rem;">VIP EV</span>' : ''}
                    <div style="font-size:0.75rem; color:var(--text-muted);">${d.id} • ${d.cabId}</div>
                </div>
                <span class="driver-status-badge ${d.isAvailable ? 'available' : 'ontrip'}">${d.isAvailable ? 'Available' : 'Busy'}</span>
            </div>
            <div style="font-size:0.82rem; color:#cbd5e1; display:flex; justify-content:space-between;">
                <span><i class="fa-solid fa-location-dot text-cyan"></i> ${d.location}</span>
                <span class="text-gold">★ ${d.rating.toFixed(1)}</span>
            </div>
        </div>
    `).join('');
}

async function toggleCurrentDriverAvailability() {
    if (!currentUser || currentUser.role !== 'driver') return;
    const drv = currentUser.userObject;

    const res = await callCppBackend({
        action: 'toggle_driver_status',
        driver_id: drv.id
    });

    if (res.status === 'success') {
        drv.isAvailable = res.isAvailable;
        renderDriverPortal();
        logAudit('driver', `Driver ${drv.name} duty status toggled to: ${res.statusText}`);
        showToast(`Duty Status Updated to: ${res.statusText}`, "info");
        refreshAdminDashboard();
    } else {
        showToast(res.message || "Failed to update driver status!", "danger");
    }
}

// --- ADMIN DASHBOARD & TELEMETRY (LOADED FROM C++ BACKEND) ---
async function refreshAdminDashboard() {
    const res = await callCppBackend({ action: 'get_all_data' });
    if (res.status !== 'success') return;

    const customers = res.customers || [];
    const drivers = res.drivers || [];
    const trips = res.trips || [];

    const totalRevenue = trips.reduce((sum, t) => sum + t.fare, 0);
    document.getElementById('statTotalUsers').innerText = `${customers.length} Passengers / ${drivers.length} Drivers`;
    document.getElementById('statTotalRevenue').innerText = `₹${totalRevenue.toFixed(2)}`;
    document.getElementById('statTotalTrips').innerText = `${trips.length} Trips`;

    // Customers Table
    const custBody = document.getElementById('adminCustomersTableBody');
    if (custBody) {
        custBody.innerHTML = customers.map(c => `
            <tr>
                <td><strong>${c.id}</strong></td>
                <td>${c.name}</td>
                <td>${c.phone}</td>
                <td>${c.email}</td>
                <td><strong class="text-green">₹${c.wallet.toFixed(2)}</strong></td>
                <td><span class="text-gold"><i class="fa-solid fa-star"></i> ${c.rating.toFixed(1)}</span></td>
            </tr>
        `).join('');
    }

    // Drivers Table
    const drvBody = document.getElementById('adminDriversTableBody');
    if (drvBody) {
        drvBody.innerHTML = drivers.map(d => `
            <tr>
                <td><strong>${d.id}</strong></td>
                <td>${d.name}</td>
                <td>${d.phone}</td>
                <td>${d.license}</td>
                <td>${d.cabId || 'Unassigned'}</td>
                <td>${d.location}</td>
                <td><span class="driver-status-badge ${d.isAvailable ? 'available' : 'ontrip'}">${d.isAvailable ? 'Available' : 'On Trip'}</span></td>
                <td><strong class="text-green">₹${d.earnings.toFixed(2)}</strong></td>
            </tr>
        `).join('');
    }

    // Trips Table
    const tripBody = document.getElementById('adminTripsTableBody');
    if (tripBody) {
        tripBody.innerHTML = trips.map(t => `
            <tr>
                <td><strong>${t.tripId}</strong></td>
                <td>${t.timestamp}</td>
                <td>${t.customerName}</td>
                <td>${t.driverName}</td>
                <td>${t.cabType} [${t.cabPlate}]</td>
                <td>${t.pickup} ➔ ${t.drop}</td>
                <td>${t.distance} km</td>
                <td><strong class="text-green">₹${t.fare.toFixed(2)}</strong></td>
                <td>${t.status === 3 ? '<span class="pill-badge" style="background:rgba(239,68,68,0.2);color:#f87171;">Cancelled</span>' : '<span class="pill-badge green">Completed</span>'}</td>
            </tr>
        `).join('');
    }

    renderAuditFeed();
    refreshOOPTelemetry();
}

function logAudit(type, message) {
    auditLogs.unshift({
        badge: type,
        category: type.toUpperCase(),
        text: message,
        timestamp: new Date().toLocaleTimeString()
    });
    renderAuditFeed();
}

function renderAuditFeed() {
    const feed = document.getElementById('auditLogFeed');
    if (!feed) return;
    feed.innerHTML = auditLogs.slice(0, 15).map(log => `
        <div class="audit-item">
            <span class="audit-badge ${log.badge}">${log.category}</span>
            <div class="audit-text">
                <p>${log.text}</p>
                <small>${log.timestamp}</small>
            </div>
        </div>
    `).join('');
}

// SETUP EVENT LISTENERS & INITIALIZATION
document.addEventListener('DOMContentLoaded', () => {
    initHybridMapEngine();
    setupCitySelectors();
    setupAutocompleteInputs();
    
    document.querySelectorAll('.nav-btn').forEach(btn => {
        btn.addEventListener('click', () => {
            switchTab(btn.dataset.tab);
        });
    });

    document.querySelectorAll('.cab-card').forEach(card => {
        card.addEventListener('click', () => {
            document.querySelectorAll('.cab-card').forEach(c => c.classList.remove('active'));
            card.classList.add('active');
            selectedCabType = card.dataset.cabtype;
            if (currentEstimatedDistanceKm > 0) updateEcoAndSplitBanner(currentEstimatedDistanceKm);
        });
    });

    document.getElementById('btnEstimateDistance').addEventListener('click', calculateOSRMRoute);
    document.getElementById('btnConfirmBooking').addEventListener('click', processBooking);

    document.getElementById('btnCloseReceipt').addEventListener('click', () => {
        document.getElementById('receiptModal').classList.add('hidden');
    });

    document.getElementById('btnProcessRecharge').addEventListener('click', async () => {
        const amt = parseFloat(document.getElementById('inputRechargeAmount').value);
        const method = document.getElementById('paymentMethodSelect').value;

        if (amt > 0 && currentUser && currentUser.role === 'passenger') {
            const cust = currentUser.userObject;
            const res = await callCppBackend({
                action: 'add_funds',
                customer_id: cust.id,
                amount: amt.toString(),
                method: method
            });

            if (res.status === 'success') {
                cust.wallet = res.wallet;
                logAudit('wallet', `Passenger ${cust.name} deposited ₹${amt.toFixed(2)} via ${method} (Processed in C++).`);
                updateHeaderBadges();
                renderCustomerWalletSection();
                showToast(`Deposited ₹${amt.toFixed(2)} to wallet!`, "success");
                document.getElementById('inputRechargeAmount').value = '';
                refreshAdminDashboard();
            } else {
                showToast(res.message || "Recharge failed!", "danger");
            }
        }
    });

    // Check C++ backend status
    callCppBackend({ action: 'get_all_data' }).then(res => {
        if (res.status === 'success') {
            logAudit('user', `Connected to C++ Backend (${res.customers.length} passengers, ${res.drivers.length} drivers loaded from CSV).`);
            refreshAdminDashboard();
        }
    });
});

function setRecharge(amt) {
    document.getElementById('inputRechargeAmount').value = amt;
}

async function exportCSVFiles() {
    const res = await callCppBackend({ action: 'get_all_data' });
    if (res.status !== 'success') {
        showToast("Failed to fetch C++ data for CSV export.", "danger");
        return;
    }
    const trips = res.trips || [];
    const rows = ["TripID,Timestamp,Customer,Driver,Cab,Pickup,Dropoff,DistanceKm,FareINR,Status"];
    trips.forEach(t => {
        rows.push(`"${t.tripId}","${t.timestamp}","${t.customerName}","${t.driverName}","${t.cabType}","${t.pickup}","${t.drop}",${t.distance},${t.fare},${t.status === 3 ? 'Cancelled' : 'Completed'}`);
    });
    const blob = new Blob([rows.join('\n')], { type: 'text/csv;charset=utf-8;' });
    const link = document.createElement('a');
    link.href = URL.createObjectURL(blob);
    link.download = 'cab_express_trips_export.csv';
    link.click();
    showToast("Exported trips to cab_express_trips_export.csv (Synced with C++ CSVs)!", "success");
}

function resetSystemData() {
    showToast("System CSVs are safely persisted on C++ backend. Delete *.csv and restart CabWebServer.exe to factory reset.", "info");
}

// ============================================================================
// NEW FEATURE 1: FORMAL C++ TAX INVOICE & RECEIPT GENERATOR (Units 4 & 5)
// ============================================================================
let activeReceiptTripId = null;
let activeReceiptCorporate = false;
let activeReceiptPlainText = '';

async function openFormalCppReceipt(tripId, isCorporate = false) {
    activeReceiptTripId = tripId;
    activeReceiptCorporate = isCorporate;

    const res = await callCppBackend({
        action: 'generate_receipt',
        trip_id: tripId,
        corporate: isCorporate ? '1' : '0'
    });

    if (res.status !== 'success') {
        showToast(res.message || 'Could not generate C++ receipt.', 'danger');
        return;
    }

    activeReceiptPlainText = res.formattedText || '';
    const modal = document.getElementById('receiptModal');
    const body = document.getElementById('receiptBody');
    const ratingBox = document.getElementById('receiptRatingBox');
    if (ratingBox) ratingBox.classList.add('hidden');

    body.innerHTML = `
        <div style="display:flex; justify-content:space-between; margin-bottom:0.5rem; font-size:0.82rem; color:var(--text-muted);">
            <span>Invoice: <strong class="text-cyan">${res.invoiceNumber}</strong></span>
            <span>Mode: <strong>${isCorporate ? 'Corporate GSTIN' : 'Standard Tax Invoice'}</strong></span>
        </div>
        <pre style="background:rgba(15,23,42,0.85); color:#e2e8f0; padding:0.9rem; border-radius:10px; font-family:'JetBrains Mono', monospace; font-size:0.74rem; line-height:1.45; overflow-x:auto; border:1px solid rgba(255,255,255,0.1); white-space:pre;">${activeReceiptPlainText.replace(/</g, '&lt;')}</pre>
        <div style="display:flex; justify-content:space-between; margin-top:0.6rem; font-size:0.78rem; color:var(--text-muted);">
            <span>Base: ₹${res.baseCharge.toFixed(2)} | Platform: ₹${res.platformFee.toFixed(2)}</span>
            <span>CGST+SGST (5%): ₹${(res.cgst + res.sgst).toFixed(2)}</span>
        </div>
    `;

    const btnCorp = document.getElementById('btnToggleCorpInvoice');
    if (btnCorp) {
        btnCorp.innerHTML = isCorporate
            ? '<i class="fa-solid fa-user"></i> Standard Invoice'
            : '<i class="fa-solid fa-building"></i> GST Corporate';
    }

    modal.classList.remove('hidden');
    logAudit('wallet', `Generated C++ ${isCorporate ? 'Corporate GST' : 'Standard'} Invoice ${res.invoiceNumber} (Total Invoices: ${res.totalInvoicesGenerated}).`);
}

function toggleCorporateReceiptMode() {
    if (!activeReceiptTripId) {
        showToast('Open a trip receipt from Wallet History first to toggle Corporate GST.', 'info');
        return;
    }
    openFormalCppReceipt(activeReceiptTripId, !activeReceiptCorporate);
}

function downloadCurrentReceiptTxt() {
    if (!activeReceiptPlainText) {
        const bodyText = document.getElementById('receiptBody')?.innerText || '';
        if (!bodyText) return;
        activeReceiptPlainText = bodyText;
    }
    const blob = new Blob([activeReceiptPlainText], { type: 'text/plain;charset=utf-8;' });
    const link = document.createElement('a');
    link.href = URL.createObjectURL(blob);
    link.download = `CabExpress_Invoice_${activeReceiptTripId || 'Trip'}.txt`;
    link.click();
    showToast('Official C++ Invoice downloaded as .TXT!', 'success');
}

// ============================================================================
// NEW FEATURE 2: EXTRA ANALYTICS ENGINE (Unit 6 MetricAggregator<T>)
// ============================================================================
async function refreshFleetAnalytics() {
    const res = await callCppBackend({ action: 'get_fleet_analytics' });
    if (res.status !== 'success') return;

    const setEl = (id, val) => {
        const el = document.getElementById(id);
        if (el) el.innerText = val;
    };

    setEl('anCompletionRate', `${res.completionRatePct.toFixed(1)}% (${res.completedTrips}/${res.totalTrips})`);
    setEl('anUtilization', `${res.fleetUtilizationPct.toFixed(1)}% (${res.busyCabs}/${res.totalCabs} busy)`);
    setEl('anAvgFare', `₹${res.averageFare.toFixed(2)}`);
    setEl('anFareStdDev', `₹${res.fareStdDev.toFixed(2)}`);
    setEl('anMaxFare', `₹${res.maxFare.toFixed(2)}`);
    setEl('anTopDriver', `${res.topDriverName} (₹${res.topDriverEarnings.toFixed(0)})`);

    const catEl = document.getElementById('fleetCategoryBreakdown');
    if (catEl && Array.isArray(res.categories)) {
        if (res.categories.length === 0) {
            catEl.innerHTML = '<span>No completed trips recorded yet for category breakdown.</span>';
        } else {
            catEl.innerHTML = `<strong>Category Revenue Breakdown (STL &amp; Lambda Aggregated):</strong><div style="display:flex; flex-wrap:wrap; gap:0.65rem; margin-top:0.5rem;">` +
                res.categories.map(c =>
                    `<span class="pill-badge cyan">${c.category}: ${c.trips} trips • ₹${c.revenue.toFixed(2)} • ${c.distance.toFixed(1)} km</span>`
                ).join('') + `</div>`;
        }
    }
}

// ============================================================================
// NEW FEATURE 3: VOICE NAVIGATION SIMULATOR (Unit 4 Polymorphism + Web Speech)
// ============================================================================
let voiceNavTimerIds = [];
let isVoiceNavRunning = false;

function stopVoiceNavSimulation() {
    voiceNavTimerIds.forEach(id => clearTimeout(id));
    voiceNavTimerIds = [];
    isVoiceNavRunning = false;
    if ('speechSynthesis' in window) {
        window.speechSynthesis.cancel();
    }
    const btn = document.getElementById('btnVoiceNavSim');
    if (btn) {
        btn.classList.remove('active');
        btn.innerHTML = '<i class="fa-solid fa-volume-high"></i> Voice Nav';
    }
}

async function startVoiceNavSimulation() {
    if (isVoiceNavRunning) {
        stopVoiceNavSimulation();
        showToast('Voice Navigation Simulation stopped.', 'info');
        return;
    }

    const pickup = document.getElementById('pickupSearchInput')?.value?.trim() || 'VIT Pune (Bibwewadi Campus)';
    const drop = document.getElementById('dropSearchInput')?.value?.trim() || 'Pune Railway Station';
    const distKm = (typeof currentEstimatedDistanceKm !== 'undefined' && currentEstimatedDistanceKm > 0) ? currentEstimatedDistanceKm : 8.5;

    const res = await callCppBackend({
        action: 'get_voice_maneuvers',
        pickup: pickup,
        drop: drop,
        distance_km: distKm.toString(),
        route_tag: 'FASTEST'
    });

    if (res.status !== 'success' || !Array.isArray(res.maneuvers) || res.maneuvers.length === 0) {
        showToast(res.message || 'Voice navigation sequence unavailable.', 'danger');
        return;
    }

    isVoiceNavRunning = true;
    const btn = document.getElementById('btnVoiceNavSim');
    if (btn) {
        btn.classList.add('active');
        btn.innerHTML = '<i class="fa-solid fa-stop"></i> Stop Voice';
    }

    logAudit('ride', `Voice Navigation Engine synthesized ${res.maneuvers.length} polymorphic C++ maneuvers (${pickup} -> ${drop}).`);

    res.maneuvers.forEach((m, idx) => {
        const timerId = setTimeout(() => {
            if (!isVoiceNavRunning) return;
            showToast(`${m.icon} ${m.spokenPrompt}`, idx === res.maneuvers.length - 1 ? 'success' : 'info');

            if ('speechSynthesis' in window) {
                const utter = new SpeechSynthesisUtterance(m.spokenPrompt);
                utter.lang = 'en-IN';
                utter.rate = 1.03;
                window.speechSynthesis.speak(utter);
            }

            if (idx === res.maneuvers.length - 1) {
                setTimeout(() => stopVoiceNavSimulation(), 3500);
            }
        }, idx * 4200);
        voiceNavTimerIds.push(timerId);
    });
}

