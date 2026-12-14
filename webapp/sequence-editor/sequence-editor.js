/* BR-DRUM Sequence Editor */

const DRUM_NAMES = [
    'KICK', 'SNARE', 'HH-C', 'HH-O', 'CLAP',
    'TOM-L', 'TOM-M', 'TOM-H', 'RIM', 'COW',
    'KICK2', 'SNARE2', 'PEDAL', 'SHAKER', 'CONGA', 'PERC'
];

const MODES = ['GRIDS', 'RANDOM', 'EUCLIDEAN', 'TURING', 'MIDI'];

class SequenceEditor {
    constructor() {
        this.patterns = [];
        this.currentRow = 0;
        this.currentStep = 0;
        this.bpm = 120;
        
        // Initialize empty patterns (16 rows x 16 steps)
        for (let i = 0; i < 16; i++) {
            this.patterns.push(new Array(16).fill(false));
        }
        
        this.init();
    }
    
    init() {
        this.renderGrid();
        this.setupControls();
        this.loadFromStorage();
    }
    
    renderGrid() {
        const container = document.getElementById('grid-container');
        container.innerHTML = '';
        
        for (let row = 0; row < 16; row++) {
            // Row label
            const label = document.createElement('div');
            label.className = 'row-label' + (row === this.currentRow ? ' selected' : '');
            label.textContent = DRUM_NAMES[row];
            label.addEventListener('click', () => this.selectRow(row));
            container.appendChild(label);
            
            // Steps
            for (let step = 0; step < 16; step++) {
                const cell = document.createElement('div');
                cell.className = 'step';
                if (this.patterns[row][step]) cell.classList.add('active');
                if (step === this.currentStep) cell.classList.add('current');
                
                cell.addEventListener('click', () => this.toggleStep(row, step));
                container.appendChild(cell);
            }
        }
    }
    
    selectRow(row) {
        this.currentRow = row;
        document.getElementById('selected-row-display').textContent = DRUM_NAMES[row];
        this.renderGrid();
    }
    
    toggleStep(row, step) {
        this.patterns[row][step] = !this.patterns[row][step];
        this.renderGrid();
        this.saveToStorage();
    }
    
    setupControls() {
        document.getElementById('clear-btn').addEventListener('click', () => this.clearAll());
        document.getElementById('randomize-btn').addEventListener('click', () => this.randomize());
        document.getElementById('export-btn').addEventListener('click', () => this.exportJSON());
        document.getElementById('import-btn').addEventListener('click', () => this.importJSON());
    }
    
    clearAll() {
        for (let row = 0; row < 16; row++) {
            for (let step = 0; step < 16; step++) {
                this.patterns[row][step] = false;
            }
        }
        this.renderGrid();
        this.saveToStorage();
    }
    
    randomize() {
        for (let row = 0; row < 16; row++) {
            for (let step = 0; step < 16; step++) {
                this.patterns[row][step] = Math.random() > 0.7;
            }
        }
        this.renderGrid();
        this.saveToStorage();
    }
    
    exportJSON() {
        const data = {
            version: '1.0',
            bpm: this.bpm,
            patterns: this.patterns.map(row => row.map(v => v ? 1 : 0))
        };
        
        const blob = new Blob([JSON.stringify(data, null, 2)], { type: 'application/json' });
        const url = URL.createObjectURL(blob);
        const a = document.createElement('a');
        a.href = url;
        a.download = 'brdrum-pattern.json';
        a.click();
        URL.revokeObjectURL(url);
    }
    
    importJSON() {
        const input = document.createElement('input');
        input.type = 'file';
        input.accept = '.json';
        input.addEventListener('change', (e) => {
            const file = e.target.files[0];
            if (!file) return;
            
            const reader = new FileReader();
            reader.onload = (ev) => {
                try {
                    const data = JSON.parse(ev.target.result);
                    if (data.patterns && Array.isArray(data.patterns)) {
                        this.patterns = data.patterns.map(row => row.map(v => v === 1));
                        if (data.bpm) this.bpm = data.bpm;
                        this.renderGrid();
                        this.saveToStorage();
                    }
                } catch (err) {
                    alert('Invalid JSON file');
                }
            };
            reader.readAsText(file);
        });
        input.click();
    }
    
    saveToStorage() {
        try {
            localStorage.setItem('brdrum-sequence-patterns', JSON.stringify(this.patterns));
            localStorage.setItem('brdrum-sequence-bpm', this.bpm.toString());
        } catch (e) {
            console.warn('Could not save to localStorage:', e);
        }
    }
    
    loadFromStorage() {
        try {
            const saved = localStorage.getItem('brdrum-sequence-patterns');
            if (saved) {
                this.patterns = JSON.parse(saved);
            }
            const bpm = localStorage.getItem('brdrum-sequence-bpm');
            if (bpm) this.bpm = parseInt(bpm, 10);
            
            document.getElementById('bpm-display').textContent = this.bpm;
            this.renderGrid();
        } catch (e) {
            console.warn('Could not load from localStorage:', e);
        }
    }
}

// Initialize when DOM is ready
document.addEventListener('DOMContentLoaded', () => {
    window.sequenceEditor = new SequenceEditor();
});