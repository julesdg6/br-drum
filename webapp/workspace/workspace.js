/* BR-DRUM Workspace - Main Application Logic */

class Workspace {
    constructor() {
        this.currentTab = 'emulator';
        this.sharedState = {
            bpm: 120,
            currentPattern: 1,
            isPlaying: false,
            selectedKit: null,
            breakData: null
        };
        
        this.init();
    }
    
    init() {
        this.setupTabNavigation();
        this.setupTransportControls();
        this.loadSharedState();
        this.setupStateSync();
    }
    
    setupTabNavigation() {
        const tabs = document.querySelectorAll('.tab-btn');
        const contents = document.querySelectorAll('.tab-content');
        
        tabs.forEach(tab => {
            tab.addEventListener('click', () => {
                const tabName = tab.dataset.tab;
                this.switchTab(tabName);
            });
        });
    }
    
    switchTab(tabName) {
        // Update button states
        document.querySelectorAll('.tab-btn').forEach(btn => {
            btn.classList.toggle('active', btn.dataset.tab === tabName);
        });
        
        // Update content visibility
        document.querySelectorAll('.tab-content').forEach(content => {
            content.classList.toggle('active', content.id === `${tabName}-tab`);
        });
        
        this.currentTab = tabName;
        this.saveSharedState();
    }
    
    setupTransportControls() {
        const playBtn = document.getElementById('play-btn');
        const stopBtn = document.getElementById('stop-btn');
        
        if (playBtn) {
            playBtn.addEventListener('click', () => this.play());
        }
        
        if (stopBtn) {
            stopBtn.addEventListener('click', () => this.stop());
        }
    }
    
    play() {
        this.sharedState.isPlaying = true;
        this.updateTransportStatus();
        this.broadcastToIframes({ type: 'transport', action: 'play' });
        this.saveSharedState();
    }
    
    stop() {
        this.sharedState.isPlaying = false;
        this.updateTransportStatus();
        this.broadcastToIframes({ type: 'transport', action: 'stop' });
        this.saveSharedState();
    }
    
    updateTransportStatus() {
        const statusEl = document.getElementById('transport-status');
        if (statusEl) {
            statusEl.textContent = this.sharedState.isPlaying ? 'PLAYING' : 'STOPPED';
            statusEl.classList.toggle('playing', this.sharedState.isPlaying);
        }
        
        const bpmEl = document.getElementById('bpm-display');
        if (bpmEl) {
            bpmEl.textContent = `${this.sharedState.bpm} BPM`;
        }
    }
    
    broadcastToIframes(message) {
        document.querySelectorAll('.tab-content iframe').forEach(iframe => {
            try {
                iframe.contentWindow.postMessage(message, '*');
            } catch (e) {
                console.warn('Could not send message to iframe:', e);
            }
        });
    }
    
    setupStateSync() {
        // Listen for messages from iframes
        window.addEventListener('message', (event) => {
            if (event.data.type === 'state-update') {
                this.handleStateUpdate(event.data.payload);
            }
        });
    }
    
    handleStateUpdate(update) {
        switch (update.field) {
            case 'bpm':
                this.sharedState.bpm = update.value;
                this.updateTransportStatus();
                break;
            case 'pattern':
                this.sharedState.currentPattern = update.value;
                document.getElementById('current-pattern').textContent = update.value;
                break;
            case 'kit':
                this.sharedState.selectedKit = update.value;
                break;
        }
        this.saveSharedState();
    }
    
    saveSharedState() {
        try {
            localStorage.setItem('brdrum-workspace-state', JSON.stringify(this.sharedState));
        } catch (e) {
            console.warn('Could not save state to localStorage:', e);
        }
    }
    
    loadSharedState() {
        try {
            const saved = localStorage.getItem('brdrum-workspace-state');
            if (saved) {
                this.sharedState = { ...this.sharedState, ...JSON.parse(saved) };
                this.updateTransportStatus();
            }
        } catch (e) {
            console.warn('Could not load state from localStorage:', e);
        }
    }
}

// Initialize workspace when DOM is ready
document.addEventListener('DOMContentLoaded', () => {
    window.workspace = new Workspace();
});