import React from 'react';
import { Composition } from 'remotion';
import { EyesOnly, editMetadata } from './EyesOnly';

export const RemotionRoot: React.FC = () => (
  <Composition
    id="EyesOnly"
    component={EyesOnly as any}
    defaultProps={{ edit: 'eyes/edit.json' }}
    calculateMetadata={editMetadata as any}
    durationInFrames={30}
    fps={30}
    width={1920}
    height={1080}
  />
);
