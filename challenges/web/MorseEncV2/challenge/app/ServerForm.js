'use client'

import { useState } from 'react'
import { encodeMessage } from './actions'

const inputStyle = {
  marginTop: '0.5rem',
  padding: '0.75rem',
  fontSize: '1rem',
  fontFamily: 'monospace',
  border: '2px solid #2d5016',
  borderRadius: '8px',
  width: '100%',
  boxSizing: 'border-box',
  resize: 'vertical',
}

const buttonStyle = {
  marginTop: '0.75rem',
  padding: '0.75rem 1.5rem',
  backgroundColor: '#2d5016',
  color: 'white',
  border: 'none',
  borderRadius: '8px',
  fontSize: '1rem',
  fontWeight: 'bold',
  cursor: 'pointer',
}

export default function ServerForm() {
  const [result, setResult] = useState('')

  async function handleEncode(formData) {
    const data = formData.get('text')
    if (!data) return
    setResult(await encodeMessage(data))
  }

  return (
    <div style={{ maxWidth: '600px' }}>
      <div style={{
        padding: '1.5rem',
        backgroundColor: 'white',
        border: '1px solid #d4cfbf',
        borderRadius: '12px',
      }}>
        <h3 style={{ margin: '0 0 0.75rem', color: '#2d5016' }}>Encoder un message</h3>
        <form action={handleEncode}>
          <label style={{ fontWeight: 'bold', color: '#2d5016' }}>
            Ton message:
          </label>
          <br />
          <textarea
            name="text"
            rows={3}
            style={inputStyle}
            placeholder="Tape ton message secret ici..."
          />
          <br />
          <button type="submit" style={buttonStyle}>
            Encoder
          </button>
        </form>
        {result && (
          <div style={{
            marginTop: '1rem',
            padding: '1.25rem',
            backgroundColor: '#f5f0e1',
            border: '2px dashed #2d5016',
            borderRadius: '8px',
            fontFamily: 'monospace',
            fontSize: '1.2rem',
            letterSpacing: '0.1em',
            lineHeight: '1.8',
            wordBreak: 'break-all',
          }}>
            <strong style={{ color: '#2d5016', fontSize: '0.9rem', letterSpacing: '0' }}>
              Message encod&eacute;:
            </strong>
            <p style={{ margin: '0.5rem 0 0' }}>{result}</p>
          </div>
        )}
      </div>
    </div>
  )
}
